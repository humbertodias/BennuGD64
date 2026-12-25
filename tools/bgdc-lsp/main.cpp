// bgdc-lsp: Language Server Protocol for BennuGD over standard input and output.
//
// Every analysis runs "bgdc --symbols" on the main source that a document belongs
// to, with the unsaved text of open documents passed as overlays (see
// core/bgdc/src/c_symbols.c). The compiler resolves include, #define, import and
// the module functions, so the editor sees what the compiler sees. bgdc stops at
// the first error; completion then uses the symbols declared up to it.
#include "../bgdi-dap/process.h"
#include BENNUGD_GIT_HEADER
#include "function_docs.h"
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <process.h>
#define getpid _getpid
#else
#include <csignal>
#include <sys/resource.h>
#include <unistd.h>
#endif

using Json = nlohmann::json;
using std::vector;

// ---------------------------------------------------------------------------
// Text

static string upper(string s) {
    for (auto &c : s)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

static string lower(string s) {
    for (auto &c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// The compiler accepts letters, digits, _ and bytes above 0x7F in identifiers.
static bool word_char(char c) {
    auto u = static_cast<unsigned char>(c);
    return std::isalnum(u) || c == '_' || u >= 0x80;
}

static vector<string> split_lines(const string &text) {
    vector<string> lines;
    size_t start = 0;
    for (;;) {
        auto end   = text.find('\n', start);
        string line = text.substr(start, end == string::npos ? string::npos : end - start);
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        lines.push_back(line);
        if (end == string::npos)
            return lines;
        start = end + 1;
    }
}

static int utf8_length(unsigned char c) {
    return c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
}

// LSP columns count UTF-16 code units; sources are UTF-8 or single-byte text.
static int utf16_column(const string &line, size_t byte) {
    int column = 0;
    for (size_t i = 0; i < byte && i < line.size();) {
        int n = utf8_length(static_cast<unsigned char>(line[i]));
        column += n == 4 ? 2 : 1;
        i += n;
    }
    return column;
}

static size_t byte_index(const string &line, int character) {
    size_t i   = 0;
    int column = 0;
    while (i < line.size() && column < character) {
        int n = utf8_length(static_cast<unsigned char>(line[i]));
        column += n == 4 ? 2 : 1;
        i += n;
    }
    return std::min(i, line.size());
}

// The first case-insensitive, whole-word occurrence of name in line.
static size_t find_word(const string &line, const string &name, size_t from = 0) {
    if (name.empty())
        return string::npos;
    auto wanted = upper(name);
    auto text   = upper(line);
    for (auto pos = text.find(wanted, from); pos != string::npos; pos = text.find(wanted, pos + 1)) {
        bool before = pos == 0 || !word_char(text[pos - 1]);
        bool after  = pos + wanted.size() >= text.size() || !word_char(text[pos + wanted.size()]);
        if (before && after)
            return pos;
    }
    return string::npos;
}

static Json position(int line, int character) {
    return {{"line", line}, {"character", character}};
}

static Json range(int line, int start, int end) {
    return {{"start", position(line, start)}, {"end", position(line, end)}};
}

// ---------------------------------------------------------------------------
// Paths

static string decode(const string &s) {
    string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int value = 0;
            auto result = std::from_chars(s.data() + i + 1, s.data() + i + 3, value, 16);
            if (result.ec == std::errc{} && result.ptr == s.data() + i + 3) {
                out += static_cast<char>(value);
                i += 2;
                continue;
            }
        }
        out += s[i];
    }
    return out;
}

static fs::path uri_to_path(const string &uri) {
    if (uri.rfind("file://", 0) != 0)
        return {};
    auto rest = uri.substr(7);
    auto slash = rest.find('/');
    if (slash == string::npos)
        return {};
    string path = decode(rest.substr(slash));
#ifdef _WIN32
    if (path.size() > 2 && path[0] == '/' && path[2] == ':')
        path.erase(0, 1);
#endif
    return fs::u8path(path);
}

static string path_to_uri(const fs::path &path) {
    string text = path.generic_u8string();
#ifdef _WIN32
    if (!text.empty() && text[0] != '/')
        text = "/" + text;
#endif
    static const char *hex = "0123456789ABCDEF";
    string uri = "file://";
    for (unsigned char c : text) {
        if (std::isalnum(c) || strchr("/-._~", c))
            uri += static_cast<char>(c);
        else {
            uri += '%';
            uri += hex[c >> 4];
            uri += hex[c & 15];
        }
    }
    return uri;
}

// One spelling per file: symlinks resolved, and case folded on Windows.
static string file_key(const fs::path &path) {
    std::error_code ec;
    auto canonical = fs::weakly_canonical(path, ec);
    string key     = (ec ? path.lexically_normal() : canonical).generic_u8string();
#ifdef _WIN32
    key = lower(key);
#endif
    return key;
}

// ---------------------------------------------------------------------------
// Analysis results

struct Symbol {
    string name, kind, type, container, module, value, signature;
    string key;   // empty for module symbols
    fs::path path;
    int line = 0; // 1-based; 0 for module symbols
    int end  = 0; // scope records
    bool defined = true;
};

struct Diagnostic {
    bool error = true;
    string key, message, token;
    fs::path path;
    int line = 0;
};

struct Analysis {
    string root;
    vector<string> keys;
    vector<fs::path> paths;
    vector<Symbol> symbols;
    vector<Symbol> available; // exports of modules the program does not import
    vector<Diagnostic> diagnostics;
    bool complete = false;

    bool contains(const string &key) const {
        return std::find(keys.begin(), keys.end(), key) != keys.end();
    }
};

// An open document, by the URI the client uses. Through a symlink, one file can be
// open under two URIs; they share a key (file_key) but stay separate documents.
struct Document {
    string uri, text;
    fs::path path;
    int version = 0;
    string key;
    unsigned long touched = 0; // the latest edit wins when two URIs name one file
};

// ---------------------------------------------------------------------------
// Documentation of module functions: parameter names and descriptions from the
// Doxygen comments of their C implementations, collected into function_docs.h
// at build time (cmake/EmbedFunctionDocs.cmake, doc/lsp.md).

struct ParamDoc {
    string type, name, doc;
};

struct FunctionDoc {
    string doc, returns;
    vector<ParamDoc> params;
};

class FunctionDocs {
    // By name, then by parameter types as a signature spells them: "int, string".
    std::map<string, std::map<string, FunctionDoc>> by_name;

    static std::map<string, FunctionDoc> overloads(const Json &list) {
        std::map<string, FunctionDoc> result;
        for (auto &item : list) {
            FunctionDoc d;
            d.doc     = item.value("doc", "");
            d.returns = item.value("returns", "");
            string types;
            for (auto &p : item.value("params", Json::array())) {
                d.params.push_back({p.value("type", ""), p.value("name", ""), p.value("doc", "")});
                types += (types.empty() ? "" : ", ") + d.params.back().type;
            }
            result[types] = std::move(d);
        }
        return result;
    }

public:
    FunctionDocs() {
        try {
            auto all = Json::parse(reinterpret_cast<const char *>(function_docs_json));
            for (auto &[name, value] : all.items())
                by_name[name] = overloads(value);
        } catch (const std::exception &e) {
            std::cerr << "bgdc-lsp: function documentation: " << e.what() << '\n';
        }
    }

    const FunctionDoc *find(const string &name, const string &types) const {
        auto overloads = by_name.find(name);
        if (overloads == by_name.end())
            return nullptr;
        auto d = overloads->second.find(types);
        return d == overloads->second.end() ? nullptr : &d->second;
    }
};

static const FunctionDocs &function_docs() {
    static const FunctionDocs docs;
    return docs;
}

// The description, parameters and result of a function, as Markdown.
static string doc_markdown(const string &doc, const vector<std::pair<string, string>> &params, const string &returns) {
    string text = doc;
    string list;
    for (auto &[name, about] : params)
        list += "\n- `" + name + "`" + (about.empty() ? "" : " — " + about);
    if (!list.empty())
        text += (text.empty() ? "" : "\n") + list;
    if (!returns.empty())
        text += string(text.empty() ? "" : "\n\n") + "Returns: " + returns;
    return text;
}

static string doc_markdown(const FunctionDoc &d) {
    vector<std::pair<string, string>> params;
    for (auto &p : d.params)
        params.emplace_back(p.name, p.doc);
    return doc_markdown(d.doc, params, d.returns);
}

static const char *keywords[] = {
    "program", "import", "include", "const", "global", "local", "public", "private", "declare",
    "process", "function", "begin", "end", "type", "struct", "if", "elseif", "else", "switch",
    "case", "default", "loop", "while", "repeat", "until", "for", "from", "to", "step", "break",
    "continue", "return", "frame", "clone", "yield", "onexit", "onerror", "on", "exit", "error",
    "resume", "next", "goto", "jmp", "call", "and", "or", "xor", "not", "band", "bor", "bxor",
    "bnot", "sizeof", "offset", "pointer", "dup", "int", "dword", "word", "byte", "short", "char",
    "string", "float", "signed", "unsigned", "debug"};

// ---------------------------------------------------------------------------

class Server {
    std::map<string, Document> docs;     // by URI
    unsigned long edits = 0;
    std::map<string, Analysis> analyses; // by root key
    std::map<string, string> owner;      // include file key -> root key
    std::map<string, std::set<string>> published; // root key -> file keys with diagnostics sent
    std::map<string, vector<string>> disk_lines;
    string compiler;
    string compiler_problem; // set when compiler cannot write --symbols reports
    fs::path main_file;
    fs::path temp;
    vector<fs::path> folders;
    bool shut_down = false;

  public:
    bool exit_requested = false;
    int exit_code = 0;

    explicit Server(string compiler_path) : compiler(std::move(compiler_path)) {}

    void cleanup() {
        std::error_code ec;
        if (!temp.empty())
            fs::remove_all(temp, ec);
    }

    static void send(const Json &message) {
        auto data = message.dump(-1, ' ', false, Json::error_handler_t::replace);
        std::cout << "Content-Length: " << data.size() << "\r\n\r\n" << data << std::flush;
    }

    void handle(const Json &message) {
        string method = message.value("method", "");
        bool request  = message.contains("id");
        try {
            if (request) {
                if (shut_down && method != "exit")
                    return reply_error(message["id"], -32600, "Server is shut down");
                reply(message["id"], dispatch(method, message.value("params", Json::object())));
            } else
                notify(method, message.value("params", Json::object()));
        } catch (const MethodNotFound &) {
            if (request)
                reply_error(message["id"], -32601, "Unsupported request " + method);
        } catch (const std::exception &e) {
            if (request)
                reply_error(message["id"], -32603, e.what());
            else
                log(string("bgdc-lsp: ") + e.what());
        }
    }

  private:
    struct MethodNotFound {};

    static void reply(const Json &id, const Json &result) {
        send({{"jsonrpc", "2.0"}, {"id", id}, {"result", result}});
    }

    static void reply_error(const Json &id, int code, const string &text) {
        send({{"jsonrpc", "2.0"}, {"id", id}, {"error", {{"code", code}, {"message", text}}}});
    }

    static void log(const string &text) {
        send({{"jsonrpc", "2.0"},
              {"method", "window/logMessage"},
              {"params", {{"type", 3}, {"message", text}}}});
    }

    Json dispatch(const string &method, const Json &params) {
        if (method == "initialize")
            return initialize(params);
        if (method == "shutdown") {
            shut_down = true;
            return nullptr;
        }
        if (method == "textDocument/documentSymbol")
            return document_symbols(params);
        if (method == "textDocument/definition")
            return definition(params);
        if (method == "textDocument/hover")
            return hover(params);
        if (method == "textDocument/completion")
            return completion(params);
        if (method == "textDocument/signatureHelp")
            return signature_help(params);
        if (method == "textDocument/codeAction")
            return code_actions(params);
        throw MethodNotFound{};
    }

    void notify(const string &method, const Json &params) {
        if (method == "initialized") {
            check_compiler();
            scan_workspace();
        }
        else if (method == "exit") {
            exit_requested = true;
            exit_code      = shut_down ? 0 : 1;
        } else if (method == "textDocument/didOpen") {
            auto &item = params.at("textDocument");
            Document doc{item.at("uri"), item.at("text"), uri_to_path(item.at("uri")),
                         item.value("version", 0)};
            if (doc.path.empty())
                return;
            doc.key     = file_key(doc.path);
            doc.touched = ++edits;
            auto key    = doc.key;
            docs[doc.uri] = doc;
            disk_lines.erase(key);
            analyze_for(key, true);
        } else if (method == "textDocument/didChange") {
            auto it = docs.find(params.at("textDocument").value("uri", ""));
            if (it == docs.end())
                return;
            auto key = it->second.key;
            for (auto &change : params.at("contentChanges"))
                if (!change.contains("range"))
                    it->second.text = change.at("text");
            it->second.version = params.at("textDocument").value("version", 0);
            it->second.touched = ++edits;
            disk_lines.erase(key);
            analyze_for(key, true);
        } else if (method == "textDocument/didSave") {
            auto key = document_key(params);
            disk_lines.erase(key);
            analyze_for(key, true);
        } else if (method == "textDocument/didClose") {
            auto it = docs.find(params.at("textDocument").value("uri", ""));
            if (it == docs.end())
                return;
            auto uri = it->second.uri;
            auto key = it->second.key;
            docs.erase(it);
            disk_lines.erase(key);
            send({{"jsonrpc", "2.0"},
                  {"method", "textDocument/publishDiagnostics"},
                  {"params", {{"uri", uri}, {"diagnostics", Json::array()}}}});
            if (!open_document(key))
                for (auto &[root, keys] : published)
                    keys.erase(key);
        }
    }

    // ---- initialization

    Json initialize(const Json &params) {
        auto options = params.value("initializationOptions", Json::object());
        if (options.is_object()) {
            if (options.contains("compiler") && options["compiler"].is_string() &&
                !options["compiler"].get<string>().empty())
                compiler = options["compiler"];
            if (options.contains("mainFile") && options["mainFile"].is_string())
                main_file = fs::u8path(options["mainFile"].get<string>());
        }
        if (params.contains("workspaceFolders") && params["workspaceFolders"].is_array())
            for (auto &folder : params["workspaceFolders"])
                folders.push_back(uri_to_path(folder.value("uri", "")));
        else if (params.contains("rootUri") && params["rootUri"].is_string())
            folders.push_back(uri_to_path(params["rootUri"]));
        if (!main_file.empty() && main_file.is_relative() && !folders.empty())
            main_file = folders.front() / main_file;
        return {{"capabilities",
                 {{"textDocumentSync", {{"openClose", true}, {"change", 1}, {"save", true}}},
                  {"completionProvider", {{"triggerCharacters", {"."}}}},
                  {"hoverProvider", true},
                  {"definitionProvider", true},
                  {"documentSymbolProvider", true},
                  {"signatureHelpProvider", {{"triggerCharacters", {"(", ","}}}},
                  {"codeActionProvider", {{"codeActionKinds", {"quickfix"}}}}}},
                {"serverInfo", {{"name", "bgdc-lsp"}}}};
    }

    // An older bgdc, or a bgdc from another installation, has no --symbols: its
    // usage text lists the option. Say so once instead of failing every analysis.
    void check_compiler() {
        string usage;
        try {
            int code = 0;
            Process bgdc(temp_dir(), {compiler}, false);
            usage = bgdc.collect(code);
        } catch (const std::exception &e) {
            compiler_problem = "Cannot run bgdc (" + compiler + "): " + e.what();
        }
        if (compiler_problem.empty() && usage.find("--symbols") == string::npos)
            compiler_problem = "This bgdc does not support --symbols: " + compiler +
                               ". Install bgdc-lsp next to the bgdc of the same build, or set the compiler path.";
        if (!compiler_problem.empty())
            send({{"jsonrpc", "2.0"},
                  {"method", "window/showMessage"},
                  {"params", {{"type", 1}, {"message", "bgdc-lsp: " + compiler_problem}}}});
    }

    fs::path temp_dir() {
        std::error_code ec;
        if (temp.empty()) {
            temp = fs::temp_directory_path(ec) / ("bgdc-lsp-" + std::to_string(getpid()));
            fs::create_directories(temp, ec);
        }
        return temp;
    }

    // Learns which main sources include which files, so that editing an include
    // analyses the program it belongs to. Nothing is published here.
    void scan_workspace() {
        if (!main_file.empty())
            analyze(main_file, false);
        size_t count = 0;
        for (auto &folder : folders) {
            std::error_code ec;
            if (folder.empty() || !fs::is_directory(folder, ec))
                continue;
            fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end;
            for (; it != end && count < 64; it.increment(ec)) {
                if (ec)
                    break;
                auto name = it->path().filename().u8string();
                if (it->is_directory(ec)) {
                    if (it.depth() >= 3 || name.rfind('.', 0) == 0 || name.rfind("build", 0) == 0 ||
                        name == "node_modules" || name == "dist")
                        it.disable_recursion_pending();
                    continue;
                }
                if (lower(it->path().extension().u8string()) == ".prg") {
                    analyze(it->path(), false);
                    count++;
                }
            }
        }
    }

    string document_key(const Json &params) const {
        auto it = docs.find(params.at("textDocument").value("uri", ""));
        return it != docs.end() ? it->second.key : file_key(uri_to_path(params.at("textDocument").at("uri")));
    }

    // The open document of a file, most recently edited first; nullptr if none.
    const Document *open_document(const string &key) const {
        const Document *best = nullptr;
        for (auto &[uri, doc] : docs)
            if (doc.key == key && (!best || doc.touched > best->touched))
                best = &doc;
        return best;
    }

    // A path in the spelling of the workspace folder that holds it, so that the
    // client does not open a file again under its symlink-resolved name.
    fs::path client_path(const fs::path &path) const {
        auto real = fs::u8path(file_key(path));
        for (auto &folder : folders) {
            auto base = fs::u8path(file_key(folder));
            auto rel  = real.lexically_relative(base);
            if (!rel.empty() && *rel.begin() != "..")
                return folder / rel;
        }
        return path;
    }

    string client_uri(const string &key, const fs::path &path) const {
        auto doc = open_document(key);
        return doc ? doc->uri : path_to_uri(client_path(path));
    }

    // ---- running the compiler

    string root_for(const string &key) const {
        if (!main_file.empty()) {
            auto main = file_key(main_file);
            auto it   = analyses.find(main);
            if (it != analyses.end() && it->second.contains(key))
                return main;
        }
        auto it = owner.find(key);
        if (it != owner.end()) {
            auto analysis = analyses.find(it->second);
            if (analysis != analyses.end() && analysis->second.contains(key))
                return it->second;
        }
        return key;
    }

    const Analysis *analysis_for(const string &key) {
        auto root = root_for(key);
        auto it   = analyses.find(root);
        if (it == analyses.end() || !it->second.contains(key)) {
            auto doc = open_document(key);
            if (!doc)
                return nullptr;
            analyze(doc->path, true);
            it = analyses.find(root_for(key));
            if (it == analyses.end())
                return nullptr;
        }
        return &it->second;
    }

    void analyze_for(const string &key, bool publish) {
        auto root = root_for(key);
        auto doc  = open_document(root);
        fs::path path = doc ? doc->path : fs::path();
        if (path.empty()) {
            auto it = analyses.find(root);
            if (it != analyses.end() && !it->second.paths.empty())
                path = it->second.paths.front();
        }
        if (path.empty())
            path = open_document(key)->path;
        analyze(path, publish);
        // A file included by another program: analyse that program instead.
        auto again = root_for(key);
        if (again != file_key(path))
            analyze(analyses.at(again).paths.front(), publish);
    }

    void analyze(const fs::path &source, bool publish) {
        std::error_code ec;
        auto output = temp_dir() / "symbols.json";
        fs::remove(output, ec);

        vector<string> args{compiler, "--symbols", output.u8string()};
        int n = 0;
        std::set<string> overlaid;
        for (auto &[uri, open] : docs) {
            if (!overlaid.insert(open.key).second)
                continue;
            auto &doc    = *open_document(open.key);
            auto overlay = temp / ("overlay" + std::to_string(n++) + ".prg");
            std::ofstream(overlay, std::ios::binary) << doc.text;
            args.insert(args.end(), {"--overlay", doc.path.u8string(), overlay.u8string()});
        }
        auto dir = source.parent_path();
        args.insert(args.end(), {"-i", dir.u8string(), source.u8string()});

        string console;
        int code = 0;
        try {
            Process bgdc(dir.empty() ? fs::current_path() : dir, args, false);
            console = bgdc.collect(code);
        } catch (const std::exception &e) {
            console = e.what();
            code    = -1;
        }

        Analysis result;
        result.root = file_key(source);
        Json report;
        try {
            std::ifstream in(output, std::ios::binary);
            if (in)
                report = Json::parse(in);
        } catch (const std::exception &) {
            report = nullptr;
        }
        if (!report.is_object()) {
            // No report: bgdc is missing, too old for --symbols, or crashed.
            Diagnostic d;
            d.key     = result.root;
            d.path    = source;
            d.line    = 1;
            d.message = !compiler_problem.empty()
                            ? compiler_problem
                            : "bgdc could not analyse this file (" + compiler + ", exit " + std::to_string(code) +
                                  "): " + console.substr(console.size() > 400 ? console.size() - 400 : 0);
            result.keys.push_back(result.root);
            result.paths.push_back(source);
            result.diagnostics.push_back(d);
        } else
            read_report(report, result, source);

        for (size_t i = 0; i < result.keys.size(); i++)
            if (result.keys[i] != result.root)
                owner[result.keys[i]] = result.root;
        for (auto &key : result.keys)
            disk_lines.erase(key);
        auto root            = result.root;
        analyses[root]       = std::move(result);
        if (publish)
            publish_diagnostics(analyses[root]);
    }

    static void read_report(const Json &report, Analysis &result, const fs::path &source) {
        result.complete = report.value("complete", false);
        for (auto &file : report.value("files", Json::array())) {
            fs::path path = file.value("path", "").empty() ? source.parent_path() / fs::u8path(file.value("name", ""))
                                                           : fs::u8path(file.value("path", ""));
            result.paths.push_back(path);
            result.keys.push_back(file_key(path));
        }
        if (result.keys.empty()) {
            result.paths.push_back(source);
            result.keys.push_back(result.root);
        }
        auto locate = [&](int file, string &key, fs::path &path) {
            if (file >= 0 && file < static_cast<int>(result.keys.size())) {
                key  = result.keys[file];
                path = result.paths[file];
            }
        };
        for (auto &item : report.value("available", Json::array())) {
            Symbol s;
            s.name      = item.value("name", "");
            s.kind      = item.value("kind", "");
            s.type      = item.value("type", "");
            s.module    = item.value("module", "");
            s.value     = item.value("value", "");
            s.signature = item.value("signature", "");
            result.available.push_back(std::move(s));
        }
        for (auto &item : report.value("symbols", Json::array())) {
            Symbol s;
            s.name      = item.value("name", "");
            s.kind      = item.value("kind", "");
            s.type      = item.value("type", "");
            s.container = item.value("container", "");
            s.module    = item.value("module", "");
            s.value     = item.value("value", "");
            s.signature = item.value("signature", "");
            s.line      = item.value("line", 0);
            s.end       = item.value("end", 0);
            s.defined   = item.value("defined", true);
            locate(item.value("file", -1), s.key, s.path);
            result.symbols.push_back(std::move(s));
        }
        for (auto &item : report.value("diagnostics", Json::array())) {
            Diagnostic d;
            d.error   = item.value("severity", "error") == "error";
            d.message = item.value("message", "");
            d.token   = item.value("token", "");
            d.line    = item.value("line", 0);
            int file  = item.value("file", -1);
            locate(file, d.key, d.path);
            if (d.key.empty()) {
                // An import list or a module: report it on the main source.
                d.key  = result.root;
                d.path = source;
                if (item.contains("path"))
                    d.message += " (" + item.value("path", "") + ")";
                d.line = 1;
            }
            result.diagnostics.push_back(std::move(d));
        }
    }

    // ---- text of documents and files

    const vector<string> &lines(const string &key, const fs::path &path) {
        auto it = disk_lines.find(key);
        if (it != disk_lines.end())
            return it->second;
        string text;
        if (auto doc = open_document(key))
            text = doc->text;
        else {
            std::ifstream in(path, std::ios::binary);
            std::stringstream buffer;
            buffer << in.rdbuf();
            text = buffer.str();
        }
        return disk_lines[key] = split_lines(text);
    }

    string line_text(const string &key, const fs::path &path, int line) {
        auto &all = lines(key, path);
        return line >= 1 && line <= static_cast<int>(all.size()) ? all[line - 1] : string();
    }

    // The name as written at its declaration, and its range there.
    Json symbol_range(const Symbol &s, string *display = nullptr) {
        auto text = line_text(s.key, s.path, s.line);
        auto pos  = find_word(text, s.name);
        int line  = std::max(0, s.line - 1);
        if (pos == string::npos) {
            if (display)
                *display = lower(s.name);
            return range(line, 0, utf16_column(text, text.size()));
        }
        if (display)
            *display = text.substr(pos, s.name.size());
        return range(line, utf16_column(text, pos), utf16_column(text, pos + s.name.size()));
    }

    string display_name(const Symbol &s) {
        if (s.key.empty())
            return lower(s.name);
        string name;
        symbol_range(s, &name);
        return name;
    }

    // ---- diagnostics

    void publish_diagnostics(const Analysis &a) {
        std::map<string, Json> by_file;
        for (auto &key : a.keys)
            by_file[key] = Json::array();
        std::map<string, fs::path> paths;
        for (size_t i = 0; i < a.keys.size(); i++)
            paths[a.keys[i]] = a.paths[i];
        for (auto &d : a.diagnostics) {
            paths.emplace(d.key, d.path);
            auto text  = line_text(d.key, d.path, d.line);
            int line   = std::max(0, d.line - 1);
            auto token = d.token;
            if (token.size() >= 2 && token.front() == '"' && token.back() == '"')
                token = token.substr(1, token.size() - 2);
            auto pos = token.empty() ? string::npos
                       : word_char(token[0]) ? find_word(text, token)
                                             : upper(text).find(upper(token));
            Json where;
            if (pos != string::npos)
                where = range(line, utf16_column(text, pos), utf16_column(text, pos + token.size()));
            else {
                auto first = text.find_first_not_of(" \t");
                where      = range(line, first == string::npos ? 0 : utf16_column(text, first),
                                   utf16_column(text, text.size()));
            }
            by_file[d.key].push_back({{"range", where},
                                      {"severity", d.error ? 1 : 2},
                                      {"source", "bgdc"},
                                      {"message", d.message}});
        }
        auto &sent = published[a.root];
        for (auto &key : sent)
            if (!by_file.count(key) && open_document(key))
                by_file[key] = Json::array();
        sent.clear();
        for (auto &[key, list] : by_file) {
            // Every URI the file is open under, or the workspace spelling of its path.
            vector<std::pair<string, const Document *>> targets;
            for (auto &[uri, doc] : docs)
                if (doc.key == key)
                    targets.emplace_back(uri, &doc);
            if (targets.empty()) {
                if (list.empty())
                    continue;
                targets.emplace_back(path_to_uri(client_path(paths[key])), nullptr);
            }
            for (auto &[uri, doc] : targets) {
                Json params{{"uri", uri}, {"diagnostics", list}};
                if (doc)
                    params["version"] = doc->version;
                send({{"jsonrpc", "2.0"}, {"method", "textDocument/publishDiagnostics"}, {"params", params}});
            }
            if (!list.empty())
                sent.insert(key);
        }
    }

    // ---- lookups

    struct Cursor {
        string key;
        fs::path path;
        int line = 0;      // 1-based
        size_t byte = 0;   // in the line
        string text;       // the line
    };

    Cursor cursor(const Json &params) {
        Cursor c;
        auto doc = docs.find(params.at("textDocument").value("uri", ""));
        const Document *open = doc != docs.end() ? &doc->second : open_document(document_key(params));
        if (!open)
            throw std::invalid_argument("Document is not open");
        c.key  = open->key;
        c.path = open->path;
        auto &pos = params.at("position");
        c.line    = pos.at("line").get<int>() + 1;
        c.text    = line_text(c.key, c.path, c.line);
        c.byte    = byte_index(c.text, pos.at("character").get<int>());
        return c;
    }

    static string word_at(const string &text, size_t byte, size_t *start = nullptr) {
        size_t begin = byte, end = byte;
        while (begin > 0 && word_char(text[begin - 1]))
            begin--;
        while (end < text.size() && word_char(text[end]))
            end++;
        if (start)
            *start = begin;
        return text.substr(begin, end - begin);
    }

    // The process, function or main block around a line, by name.
    static string scope_at(const Analysis &a, const string &key, int line) {
        string best;
        int best_line = 0;
        for (auto &s : a.symbols)
            if (s.kind == "scope" && s.key == key && s.line <= line && line <= s.end && s.line >= best_line) {
                best      = s.name;
                best_line = s.line;
            }
        if (!best.empty())
            return best;
        // Not compiled to its END yet (an error inside it): take the last one above.
        for (auto &s : a.symbols)
            if ((s.kind == "process" || s.kind == "function") && s.key == key && s.line <= line &&
                s.line >= best_line) {
                best      = s.name;
                best_line = s.line;
            }
        return best;
    }

    static bool scoped(const Symbol &s) {
        return s.kind == "param" || s.kind == "private" || s.kind == "public";
    }

    // Declarations of name that are visible at the cursor, best first.
    vector<const Symbol *> lookup(const Analysis &a, const string &name, const Cursor &c) {
        auto wanted = upper(name);
        auto scope  = scope_at(a, c.key, c.line);
        vector<const Symbol *> local, global, members;
        for (auto &s : a.symbols) {
            if (s.name != wanted || s.kind == "scope")
                continue;
            if (scoped(s)) {
                if (s.container == scope)
                    local.push_back(&s);
            } else if (s.kind == "member")
                members.push_back(&s);
            else
                global.push_back(&s);
        }
        // A defined process before its declaration; source symbols before module ones.
        std::stable_sort(global.begin(), global.end(), [](const Symbol *x, const Symbol *y) {
            return std::make_tuple(x->key.empty(), !x->defined) < std::make_tuple(y->key.empty(), !y->defined);
        });
        auto result = local;
        result.insert(result.end(), global.begin(), global.end());
        if (result.empty() || (c.byte > 0 && member_access(c)))
            result.insert(result.begin(), members.begin(), members.end());
        return result;
    }

    // True when the word at the cursor follows a dot.
    static bool member_access(const Cursor &c) {
        size_t start = 0;
        word_at(c.text, c.byte, &start);
        while (start > 0 && (c.text[start - 1] == ' ' || c.text[start - 1] == '\t'))
            start--;
        return start > 0 && c.text[start - 1] == '.';
    }

    vector<const Symbol *> params_of(const Analysis &a, const Symbol &proc) {
        vector<const Symbol *> list;
        std::set<string> seen;
        for (auto &s : a.symbols)
            if (s.kind == "param" && s.container == proc.name && seen.insert(s.name).second)
                list.push_back(&s);
        return list;
    }

    // "int, string" from "NAME(int, string)".
    static string signature_types(const Symbol &s) {
        auto paren = s.signature.find('(');
        if (paren == string::npos || s.signature.size() < paren + 2)
            return "";
        return s.signature.substr(paren + 1, s.signature.size() - paren - 2);
    }

    static const FunctionDoc *doc_of(const Symbol &s) {
        return s.kind == "sysproc" ? function_docs().find(s.name, signature_types(s)) : nullptr;
    }

    string declaration(const Analysis &a, const Symbol &s) {
        auto name = display_name(s);
        if (s.kind == "process" || s.kind == "function") {
            // A process returns its id; only a function's return type says something.
            string text = s.kind == "function" ? "function " + s.type + " " + name + "(" : "process " + name + "(";
            bool first = true;
            for (auto *p : params_of(a, s)) {
                text += (first ? "" : ", ") + p->type + " " + display_name(*p);
                first = false;
            }
            return text + ")";
        }
        if (s.kind == "sysproc") {
            auto paren = s.signature.find('(');
            auto params = paren == string::npos ? string("()") : s.signature.substr(paren);
            if (auto *d = doc_of(s)) {
                params = "(";
                for (auto &p : d->params)
                    params += (params.size() > 1 ? ", " : "") + p.type + " " + p.name;
                params += ")";
            }
            return (s.type == "undefined" ? string() : s.type + " ") + name + params;
        }
        if (s.kind == "const")
            return "const " + name + " = " + (s.type == "string" ? "\"" + s.value + "\"" : s.value);
        if (s.kind == "define")
            return "#define " + name + " " + s.value;
        if (s.kind == "type")
            return "type " + name;
        return s.kind + " " + s.type + " " + name;
    }

    string describe(const Analysis &a, const Symbol &s) {
        string text = "```bennugd\n" + declaration(a, s) + "\n```";
        if (s.kind == "sysproc") {
            vector<const Symbol *> overloads{&s};
            for (auto &other : a.symbols)
                if (&other != &s && other.kind == "sysproc" && other.name == s.name) {
                    text.insert(text.size() - 4, "\n" + declaration(a, other));
                    overloads.push_back(&other);
                }
            // The documentation of every overload, each text and parameter once.
            vector<string> docs, results;
            vector<std::pair<string, string>> params;
            for (auto *o : overloads) {
                auto *d = doc_of(*o);
                if (!d)
                    continue;
                if (!d->doc.empty() && std::find(docs.begin(), docs.end(), d->doc) == docs.end())
                    docs.push_back(d->doc);
                if (!d->returns.empty() && std::find(results.begin(), results.end(), d->returns) == results.end())
                    results.push_back(d->returns);
                for (auto &p : d->params)
                    if (std::none_of(params.begin(), params.end(), [&](auto &q) { return q.first == p.name; }))
                        params.emplace_back(p.name, p.doc);
            }
            auto join = [](const vector<string> &list, const char *separator) {
                string out;
                for (auto &item : list)
                    out += (out.empty() ? "" : separator) + item;
                return out;
            };
            auto about = doc_markdown(join(docs, "\n\n"), params, join(results, "; "));
            if (!about.empty())
                text += "\n\n" + about;
        }
        string where;
        if (!s.container.empty())
            where = (s.kind == "member" ? "Member of " : "In ") + lower(s.container);
        if (!s.module.empty())
            where = "From " + s.module;
        if (s.kind == "type") {
            string members;
            for (auto &m : a.symbols)
                if (m.kind == "member" && m.container == s.name)
                    members += "\n    " + m.type + " " + display_name(m) + ";";
            if (!members.empty())
                text = "```bennugd\ntype " + display_name(s) + members + "\nend\n```";
        }
        return where.empty() ? text : text + "\n\n" + where;
    }

    // ---- requests

    Json definition(const Json &params) {
        auto c = cursor(params);
        auto *a = analysis_for(c.key);
        if (!a)
            return nullptr;
        auto name = word_at(c.text, c.byte);
        Json result = Json::array();
        for (auto *s : lookup(*a, name, c)) {
            if (s->key.empty())
                continue;
            result.push_back({{"uri", uri_of(*s)}, {"range", symbol_range(*s)}});
            break;
        }
        return result.empty() ? Json(nullptr) : result;
    }

    string uri_of(const Symbol &s) {
        return client_uri(s.key, s.path);
    }

    Json hover(const Json &params) {
        auto c = cursor(params);
        auto *a = analysis_for(c.key);
        if (!a)
            return nullptr;
        size_t start = 0;
        auto name    = word_at(c.text, c.byte, &start);
        auto found   = lookup(*a, name, c);
        if (name.empty() || found.empty())
            return nullptr;
        return {{"contents", {{"kind", "markdown"}, {"value", describe(*a, *found.front())}}},
                {"range", range(c.line - 1, utf16_column(c.text, start), utf16_column(c.text, start + name.size()))}};
    }

    static int completion_kind(const string &kind) {
        if (kind == "process" || kind == "function" || kind == "sysproc")
            return 3;
        if (kind == "const" || kind == "define")
            return 21;
        if (kind == "type")
            return 22;
        if (kind == "member")
            return 5;
        return 6;
    }

    Json completion(const Json &params) {
        auto c = cursor(params);
        auto *a = analysis_for(c.key);
        Json items = Json::array();
        if (!a)
            return items;
        std::set<string> seen;
        auto add = [&](const Symbol &s) {
            // Compiler internals such as #COPY# cannot be written in a program.
            if (s.name.empty() || !(std::isalpha(static_cast<unsigned char>(s.name[0])) || s.name[0] == '_'))
                return;
            if (!seen.insert(s.name).second)
                return;
            Json item{{"label", display_name(s)}, {"kind", completion_kind(s.kind)}};
            if (auto *d = doc_of(s))
                item["documentation"] = {{"kind", "markdown"}, {"value", doc_markdown(*d)}};
            if (s.kind == "sysproc")
                item["detail"] = declaration(*a, s);
            else if (s.kind != "type")
                item["detail"] = declaration(*a, s);
            items.push_back(item);
        };

        // After "name.", the members of name's type.
        size_t start = 0;
        word_at(c.text, c.byte, &start);
        size_t dot = start;
        while (dot > 0 && (c.text[dot - 1] == ' ' || c.text[dot - 1] == '\t'))
            dot--;
        if (dot > 0 && c.text[dot - 1] == '.') {
            size_t base_start = 0;
            size_t base_end   = dot - 1;
            while (base_end > 0 && (c.text[base_end - 1] == ' ' || c.text[base_end - 1] == ']'))
                base_end = c.text[base_end - 1] == ']' ? c.text.rfind('[', base_end - 1) : base_end - 1;
            auto base = word_at(c.text, base_end == string::npos ? 0 : base_end, &base_start);
            Cursor at = c;
            at.byte   = base_start;
            for (auto *s : lookup(*a, base, at)) {
                auto type = upper(s->type);
                auto cut  = type.find_first_of("[ ");
                if (cut != string::npos)
                    type = type.substr(0, cut);
                for (auto &m : a->symbols)
                    if (m.kind == "member" && (m.container == type || m.container == s->name))
                        add(m);
                break;
            }
            return items;
        }

        auto scope = scope_at(*a, c.key, c.line);
        for (auto &s : a->symbols)
            if (scoped(s) && s.container == scope)
                add(s);
        for (auto &s : a->symbols)
            if (!scoped(s) && s.kind != "member" && s.kind != "scope")
                add(s);
        for (auto *word : keywords)
            if (seen.insert(upper(word)).second)
                items.push_back({{"label", word}, {"kind", 14}});
        // Auto-import: the exports of modules not imported yet, after the rest;
        // accepting one adds the import line.
        if (!a->available.empty()) {
            std::map<string, Json> edits;
            for (auto &s : a->available) {
                if (!seen.insert(s.name).second)
                    continue;
                auto edit = edits.find(s.module);
                if (edit == edits.end())
                    edit = edits.emplace(s.module, import_edit(c.key, c.path, s.module)).first;
                Json item{{"label", lower(s.name)},
                          {"kind", completion_kind(s.kind)},
                          {"detail", declaration(*a, s) + " (import " + s.module + ")"},
                          {"labelDetails", {{"description", "import " + s.module}}},
                          {"sortText", "~" + lower(s.name)},
                          {"additionalTextEdits", Json::array({edit->second})}};
                if (auto *d = doc_of(s))
                    item["documentation"] = {{"kind", "markdown"}, {"value", doc_markdown(*d)}};
                items.push_back(std::move(item));
            }
        }
        return items;
    }

    // The edit that adds import "module" to a file: after its last import, else
    // after a PROGRAM line, else at the top; with or without ";" as the file does.
    Json import_edit(const string &key, const fs::path &path, const string &module) {
        auto &all  = lines(key, path);
        int anchor = -1;
        bool semicolon = true, imports = false;
        for (size_t i = 0; i < all.size(); i++) {
            auto text  = lower(all[i]);
            auto first = text.find_first_not_of(" \t");
            if (first == string::npos)
                continue;
            auto rest = text.substr(first);
            bool is_import = rest.rfind("import", 0) == 0 && rest.size() > 6 && (rest[6] == ' ' || rest[6] == '"');
            bool is_program = !imports && rest.rfind("program", 0) == 0 && rest.size() > 7 && rest[7] == ' ';
            if (is_import) {
                anchor    = static_cast<int>(i);
                semicolon = rest.find(';') != string::npos;
                imports   = true;
            } else if (is_program)
                anchor = static_cast<int>(i);
        }
        string line = "import \"" + module + "\"" + (semicolon ? ";" : "");
        if (anchor < 0)
            return {{"range", range(0, 0, 0)}, {"newText", line + "\n"}};
        int end = utf16_column(all[anchor], all[anchor].size());
        return {{"range", range(anchor, end, end)}, {"newText", "\n" + line}};
    }

    // Quick fix: import the module that declares a name the compiler did not know.
    Json code_actions(const Json &params) {
        Json actions = Json::array();
        auto uri     = params.at("textDocument").value("uri", "");
        auto doc     = docs.find(uri);
        const Document *open = doc != docs.end() ? &doc->second : open_document(document_key(params));
        if (!open)
            return actions;
        auto *a = analysis_for(open->key);
        if (!a || a->available.empty())
            return actions;
        std::set<string> offered;
        for (auto &d : params.value("context", Json::object()).value("diagnostics", Json::array())) {
            if (!d.contains("range"))
                continue;
            int line   = d["range"]["start"].value("line", 0) + 1;
            auto text  = line_text(open->key, open->path, line);
            auto name  = upper(word_at(text, byte_index(text, d["range"]["start"].value("character", 0))));
            for (auto &s : a->available) {
                if (s.name != name || !offered.insert(s.module).second)
                    continue;
                actions.push_back({{"title", "Import " + s.module},
                                   {"kind", "quickfix"},
                                   {"isPreferred", true},
                                   {"diagnostics", Json::array({d})},
                                   {"edit", {{"changes", {{uri, Json::array({import_edit(open->key, open->path, s.module)})}}}}}});
                break;
            }
        }
        return actions;
    }

    Json signature_help(const Json &params) {
        auto c = cursor(params);
        auto *a = analysis_for(c.key);
        if (!a)
            return nullptr;
        // Find the open parenthesis of the call around the cursor on this line.
        int depth = 0, active = 0;
        bool quoted = false;
        size_t open = string::npos;
        for (size_t i = c.byte; i-- > 0;) {
            char ch = c.text[i];
            if (ch == '"') {
                quoted = !quoted;
                continue;
            }
            if (quoted)
                continue;
            if (ch == ')')
                depth++;
            else if (ch == '(') {
                if (!depth) {
                    open = i;
                    break;
                }
                depth--;
            } else if (ch == ',' && !depth)
                active++;
        }
        if (open == string::npos)
            return nullptr;
        size_t end = open;
        while (end > 0 && (c.text[end - 1] == ' ' || c.text[end - 1] == '\t'))
            end--;
        auto name = word_at(c.text, end ? end - 1 : 0);
        if (name.empty() || !word_char(c.text[end ? end - 1 : 0]))
            return nullptr;
        Json signatures = Json::array();
        for (auto *s : lookup(*a, name, c)) {
            if (s->kind != "process" && s->kind != "function" && s->kind != "sysproc")
                continue;
            Json parameters = Json::array();
            Json signature;
            if (auto *d = doc_of(*s)) {
                for (auto &p : d->params) {
                    Json parameter{{"label", p.type + " " + p.name}};
                    if (!p.doc.empty())
                        parameter["documentation"] = p.doc;
                    parameters.push_back(parameter);
                }
                auto about = doc_markdown(d->doc, {}, d->returns);
                if (!about.empty())
                    signature["documentation"] = {{"kind", "markdown"}, {"value", about}};
            } else if (s->kind == "sysproc") {
                auto inner = signature_types(*s);
                for (size_t from = 0; !inner.empty() && from <= inner.size();) {
                    auto comma = inner.find(", ", from);
                    parameters.push_back({{"label", inner.substr(from, comma - from)}});
                    if (comma == string::npos)
                        break;
                    from = comma + 2;
                }
            } else {
                for (auto *p : params_of(*a, *s))
                    parameters.push_back({{"label", p->type + " " + display_name(*p)}});
                if (!s->defined && signatures.size())
                    continue;
            }
            signature["label"]      = declaration(*a, *s);
            signature["parameters"] = parameters;
            signatures.push_back(signature);
            if (s->kind != "sysproc")
                break;
        }
        if (signatures.empty())
            return nullptr;
        // Of the overloads, the first that takes this many arguments.
        size_t chosen = 0;
        for (size_t i = 0; i < signatures.size(); i++)
            if (static_cast<int>(signatures[i]["parameters"].size()) > active) {
                chosen = i;
                break;
            }
        return {{"signatures", signatures}, {"activeSignature", chosen}, {"activeParameter", active}};
    }

    Json document_symbols(const Json &params) {
        auto key = document_key(params);
        auto *a  = analysis_for(key);
        Json result = Json::array();
        if (!a)
            return result;
        std::map<string, int> ends;
        for (auto &s : a->symbols)
            if (s.kind == "scope" && s.key == key)
                ends[s.name] = s.end;
        auto entry = [&](const Symbol &s, int kind, const string &detail) {
            string name;
            auto selection = symbol_range(s, &name);
            auto full      = selection;
            auto end       = ends.find(s.name);
            if ((s.kind == "process" || s.kind == "function") && end != ends.end()) {
                auto last = line_text(key, s.path, end->second);
                full      = {{"start", position(s.line - 1, 0)},
                             {"end", position(end->second - 1, utf16_column(last, last.size()))}};
            }
            return Json{{"name", name}, {"kind", kind}, {"detail", detail},
                        {"range", full}, {"selectionRange", selection}, {"children", Json::array()}};
        };
        std::set<string> done;
        for (auto &s : a->symbols) {
            if (s.key != key)
                continue;
            if (s.kind == "process" || s.kind == "function") {
                // Prefer the definition over a DECLARE.
                bool later = !s.defined && std::any_of(a->symbols.begin(), a->symbols.end(), [&](const Symbol &o) {
                    return o.name == s.name && o.kind == s.kind && o.defined && o.key == key;
                });
                if (later || !done.insert(s.kind + s.name).second)
                    continue;
                auto item = entry(s, 12, declaration(*a, s));
                for (auto &v : a->symbols)
                    if (scoped(v) && v.container == s.name && v.key == key)
                        item["children"].push_back(entry(v, 13, v.kind + " " + v.type));
                result.push_back(item);
            } else if (s.kind == "type") {
                auto item = entry(s, 23, "type");
                for (auto &m : a->symbols)
                    if (m.kind == "member" && m.container == s.name && m.key == key)
                        item["children"].push_back(entry(m, 8, m.type));
                result.push_back(item);
            } else if (s.kind == "const" || s.kind == "define")
                result.push_back(entry(s, 14, declaration(*a, s)));
            else if (s.kind == "global" || s.kind == "local" ||
                     ((s.kind == "private" || s.kind == "public") && s.container == "MAIN"))
                result.push_back(entry(s, 13, s.kind + " " + s.type));
        }
        return result;
    }
};

// ---------------------------------------------------------------------------
// Transport

// An LSP message is a byte count, a blank line and a UTF-8 JSON object.
static bool receive(Json &message) {
    string line;
    size_t length = 0;
    while (std::getline(std::cin, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty()) {
            if (length)
                break;
            continue;
        }
        if (line.rfind("Content-Length:", 0) == 0) {
            auto pos = line.find_first_not_of(" \t", 15);
            const char *end = line.data() + line.size();
            if (pos == string::npos)
                throw Error("Invalid Content-Length");
            auto result = std::from_chars(line.data() + pos, end, length);
            if (result.ec != std::errc{} || result.ptr != end || !length || length > 67108864)
                throw Error("Invalid Content-Length");
        }
    }
    if (!std::cin)
        return false;
    string data(length, '\0');
    if (!std::cin.read(data.data(), length))
        return false;
    message = Json::parse(data);
    return true;
}

static string default_compiler() {
    string binary = "bgdc";
#ifdef _WIN32
    binary += ".exe";
#endif
    const char *location = SDL_GetBasePath();
    if (!location)
        return binary;
    fs::path base = fs::u8path(location);
    if (!base.has_filename())
        base = base.parent_path();
    // Installed tools are siblings. A multi-config build adds a configuration directory.
    auto build = fs::path("core") / "bgdc" / "src";
    for (auto dir : {base, base / build, base.parent_path() / build / base.filename()}) {
        std::error_code ec;
        if (fs::exists(dir / binary, ec))
            return fs::canonical(dir / binary, ec).u8string();
    }
    return binary;
}

int main(int argc, char **argv) {
    string compiler;
    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--compiler" && i + 1 < argc)
            compiler = argv[++i];
        else if (arg == "--stdio")
            continue;
        else if (arg == "-v" || arg == "--version") {
            std::cout << "bgdc-lsp " BENNUGD_VERSION "\n";
            return 0;
        } else {
            std::cerr << "Usage: bgdc-lsp [--compiler path/to/bgdc] [-v|--version]\n"
                         "Language Server Protocol over standard input and output.\n";
            return arg == "--help" ? 0 : 2;
        }
    }
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#else
    std::signal(SIGPIPE, SIG_IGN);
    // Without /proc (macOS), SDL closes every descriptor up to this limit before
    // each bgdc run; at a limit of 1048576 that costs about 80 ms per analysis.
    struct rlimit files;
    if (getrlimit(RLIMIT_NOFILE, &files) == 0 && files.rlim_cur > 1024) {
        files.rlim_cur = 1024;
        setrlimit(RLIMIT_NOFILE, &files);
    }
#endif
    std::cin.tie(nullptr);
    Server server(compiler.empty() ? default_compiler() : compiler);

    // Read on another thread so that a burst of edits to one document is analysed once.
    std::deque<Json> queue;
    std::mutex mutex;
    std::condition_variable ready;
    bool closed = false;
    std::thread reader([&] {
        try {
            Json message;
            while (receive(message)) {
                std::lock_guard lock(mutex);
                queue.push_back(std::move(message));
                ready.notify_one();
            }
        } catch (const std::exception &e) {
            std::cerr << "bgdc-lsp: " << e.what() << '\n';
        }
        std::lock_guard lock(mutex);
        closed = true;
        ready.notify_one();
    });

    for (;;) {
        Json message;
        {
            std::unique_lock lock(mutex);
            ready.wait(lock, [&] { return closed || !queue.empty(); });
            if (queue.empty())
                break;
            message = std::move(queue.front());
            queue.pop_front();
            // Skip a change that a newer change to the same document replaces.
            while (message.value("method", "") == "textDocument/didChange" && !queue.empty() &&
                   queue.front().value("method", "") == "textDocument/didChange" &&
                   queue.front()["params"]["textDocument"]["uri"] == message["params"]["textDocument"]["uri"]) {
                message = std::move(queue.front());
                queue.pop_front();
            }
        }
        server.handle(message);
        if (server.exit_requested)
            break;
    }
    int code = server.exit_requested ? server.exit_code : 1;
    server.cleanup();
    // The reader may still wait on standard input; ending the process stops it.
    reader.detach();
    std::cout.flush();
    std::_Exit(code);
}
