#pragma once
#include "connection.h"
#include "expression.h"
#include <cctype>
#include <chrono>
#include <iostream>
#include <map>
#include <memory>
#include <nlohmann/json.hpp>
#include <random>
#include <set>
#include <thread>

using Json = nlohmann::json;
using namespace std::chrono_literals;

struct Frame {
    string name;
    int pid;
    string path;
    int line;
};

struct Stop {
    int active   = 0;
    int selected = 0;
    string path;
    int line    = 0;
    bool manual = false;
    string fault;
    int depth       = 0;
    bool stepTarget = false, sourceHit = false, rejected = false, blocked = false;
    std::set<string> armed, changed;
    std::map<int, string> processes;
    std::vector<Frame> stack;
    std::map<string, Json> scopes;
};

#include "studio.h"

// launch.remote: run bgdi-debug on another machine through ssh. The DCB is
// built here, so its source paths match the editor's.
struct Remote {
    string destination, command = "ssh", directory;
    std::vector<string> options;
    bool created = false;
    // The remote command is a single string that ssh passes to the login shell.
    static string quote(const string &text) {
        string result = "'";
        for (char c : text)
            result += c == '\'' ? string("'\\''") : string(1, c);
        return result + "'";
    }
    std::vector<string> run(const string &script, const std::vector<string> &params) const {
        std::vector<string> args{command, "-T", "-o", "BatchMode=yes"};
        args.insert(args.end(), options.begin(), options.end());
        args.push_back(destination);
        string line = "sh -c " + quote(script) + " sh";
        for (auto &param : params)
            line += " " + quote(param);
        args.push_back(line);
        return args;
    }
};

class Session {
    Studio studio;
    Remote remote;
    enum class State { Initial, Ready, Configuring, Running, Stopped, Finished };
    State state  = State::Initial;
    int sequence = 1, nextId = 1, lineBase = 1, columnBase = 1;
    fs::path cwd, temp;
    std::unique_ptr<Channel> vm;
    Stop stop, incoming;
    // Keep the exact path from the DCB for arming breakpoints. IDE paths can be absolute.
    std::map<string, string> sourcePaths;
    std::map<string, std::map<int, string>> locations;
    using Lines = std::map<int, std::vector<dap::Rule>>;
    std::map<string, Lines> points;
    std::map<int, std::pair<int, string>> references;
    bool breakOnFault = true;
    std::map<int, int> frameIds;
    std::map<int, Json> variables, scopeLists;
    std::map<int, int> handles;
    bool entry = false, pausePending = false, updating = false, attached = false;
    char action = 'c';

    void send(Json packet) {
        packet["seq"] = sequence++;
        string data   = packet.dump(-1, ' ', false, Json::error_handler_t::replace);
        std::cout << "Content-Length: " << data.size() << "\r\n\r\n" << data << std::flush;
    }
    void event(const string &name, Json body = Json::object()) {
        send({{"type", "event"}, {"event", name}, {"body", body}});
    }
    void output(const string &text) {
        if (!text.empty())
            event("output", {{"category", "console"}, {"output", text}});
    }
    void answer(const Json &request, Json body = Json::object(), const string &error = {}) {
        Json reply = {{"type", "response"},
                      {"request_seq", request.at("seq")},
                      {"command", request.at("command")},
                      {"success", error.empty()}};
        if (error.empty())
            reply["body"] = body;
        else
            reply["message"] = error;
        send(reply);
    }
    void cleanup() {
        vm.reset();
        if (remote.created) {
            remote.created = false;
            try {
                Process remover(cwd, remote.run("rm -rf -- \"$1\"", {remote.directory}), false);
                int code;
                remover.collect(code);
            } catch (const std::exception &) {
            }
        }
        if (!temp.empty()) {
            std::error_code ec;
            fs::remove_all(temp, ec);
            temp.clear();
        }
    }
    void finish(int code) {
        cleanup();
        state = State::Finished;
        event("exited", {{"exitCode", code}});
        event("terminated");
    }
    fs::path absolute(const string &name) const {
        return fs::weakly_canonical(cwd / fs::u8path(name));
    }
    string pathKey(const string &name) const {
        string key = absolute(name).generic_u8string();
#ifdef _WIN32
        for (auto &c : key)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
#endif
        return key;
    }
    string tool(const Json &args, const char *option, string binary) const {
        if (args.contains(option)) {
            string name = args.at(option);
            return fs::u8path(name).has_parent_path() ? absolute(name).u8string() : name;
        }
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
        auto build = fs::path("core") / binary.substr(0, 4) / "src";
        for (auto dir : {base, base / build, base.parent_path() / build / base.filename()}) {
            if (fs::exists(dir / binary))
                return fs::canonical(dir / binary).u8string();
        }
        return binary;
    }
    // Ignore profiler, visual and replay records. Only E completes a snapshot.
    bool record(const string &text) {
        if (text.rfind("@dbg\t", 0) != 0) {
            output(text + "\n");
            return false;
        }
        if (studio.enabled && text.rfind("@dbg\tLINE\t", 0) != 0)
            studio.collect(text);
        auto end   = text.find('\t', 5);
        string tag = text.substr(5, end - 5);
        if (tag == "E")
            return true;
        if (tag == "STEP")
            incoming.stepTarget = true;
        if (tag == "H")
            incoming.sourceHit = true;
        if (tag == "X" || tag == "Y")
            incoming.rejected = true;
        if (tag == "M")
            incoming.manual = true;
        if (end == string::npos)
            return false;
        // The studio stop already owns the complete tree. Keep only the
        // fields needed for the standard stopped event in the shared parser.
        if (studio.enabled && tag != "LINE" && tag != "C" && tag != "D" && tag != "FAULT")
            return false;
        if (tag != "P" && tag != "F" && tag != "C" && tag != "V" && tag != "B" && tag != "FAULT" &&
            tag != "LINE" && tag != "D" && tag != "POINT" && tag != "K" && tag != "R")
            return false;
        std::vector<string> fields;
        for (size_t start = end + 1;; start = end + 1) {
            end = text.find('\t', start);
            fields.push_back(text.substr(start, end - start));
            if (end == string::npos)
                break;
        }
        if (tag == "K")
            incoming.depth = std::stoi(fields[0]);
        if (tag == "R" && fields[0] == "blocked")
            incoming.blocked = true;
        if (tag == "POINT")
            incoming.armed.insert(fields[0]);
        if (tag == "D" && fields.size() == 3)
            incoming.changed.insert(fields[0] + ":" + fields[1] + ":" + fields[2]);
        if (tag == "FAULT")
            incoming.fault = fields[0];
        if (tag == "B" && fields.size() == 2) {
            incoming.path = fields[0];
            incoming.line = std::stoi(fields[1]);
        }
        if (tag == "C" && fields.size() == 3) {
            incoming.active   = std::stoi(fields[0]);
            incoming.selected = std::stoi(fields[2]);
        }
        if (tag == "P" && fields.size() == 3)
            incoming.processes[std::stoi(fields[1])] = fields[0];
        if (tag == "F" && fields.size() == 4)
            incoming.stack.push_back(
                {fields[0], std::stoi(fields[1]), fields[2], std::stoi(fields[3])});
        if (tag == "V" && fields.size() >= 3) {
            for (size_t i = 3; i < fields.size(); ++i)
                fields[2] += "\t" + fields[i];
            incoming.scopes[fields[0]].push_back({{"name", fields[1]},
                                                  {"evaluateName", fields[0] + "." + fields[1]},
                                                  {"value", fields[2]},
                                                  {"variablesReference", 0}});
        }
        if (tag == "LINE" && fields.size() == 2) {
            auto &key = sourcePaths[fields[1]];
            if (key.empty())
                key = pathKey(fields[1]);
            locations[key][std::stoi(fields[0])] = fields[1];
        }
        return false;
    }
    Stop inspect(const string &command = {}) {
        if (!command.empty())
            vm->send(command);
        auto deadline = std::chrono::steady_clock::now() + 15s;
        string text;
        while (std::chrono::steady_clock::now() < deadline) {
            if (vm->line(text)) {
                if (text == "@dbg\tLINES" && command == "l")
                    return {};
                if (record(text)) {
                    Stop result = std::move(incoming);
                    incoming    = {};
                    return result;
                }
            } else {
                int code;
                if (vm->exited(code))
                    throw Error("Interpreter exited during inspection (" + std::to_string(code) +
                                ")");
                std::this_thread::sleep_for(1ms);
            }
        }
        throw Error("Timed out waiting for bgdi --debug");
    }
    // Read the first stop and the executable lines, as after a launch.
    void handshake() {
        if (studio.enabled) {
            state = State::Configuring;
            return;
        }
        stop = inspect();
        // A game that runs detached pauses for a new connection. That stop
        // only delivers the snapshot: resume unless stopOnEntry asks.
        stop.manual = false;
        if (stop.fault.empty())
            inspect("l");
        state = State::Configuring;
    }
    // Connect to a game started with bgdi-debug --debug --listen. Its DCB
    // source paths resolve against cwd, the folder it was compiled from.
    void attach(const Json &a) {
        if (state != State::Ready)
            throw Error("Initialize before attaching to one program per session");
        if (a.value("bennuStudio", 0) == 1)
            throw Error("The div-ide profile needs a launch request");
        cwd = a.contains("cwd") ? fs::canonical(fs::u8path(a.at("cwd").get<string>()))
                                : fs::current_path();
        if (!fs::is_directory(cwd))
            throw Error("cwd must be a directory: " + cwd.u8string());
        entry          = a.value("stopOnEntry", false);
        studio.enabled = false;
        string host = a.value("host", "127.0.0.1");
        int port    = a.at("port").get<int>();
        if (host.empty() || port < 1 || port > 65535)
            throw Error("attach needs a host and a port from 1 to 65535");
        output("Attaching to " + host + ":" + std::to_string(port) + "\n");
        vm       = std::make_unique<Connection>(host, port);
        attached = true;
        handshake();
    }
    void launch(const Json &a) {
        if (state != State::Ready)
            throw Error("Initialize before launching one program per session");
        auto program = fs::u8path(a.at("program").get<string>());
        if (a.contains("cwd")) {
            cwd     = fs::canonical(fs::u8path(a.at("cwd").get<string>()));
            program = cwd / program;
        } else {
            program = fs::absolute(program);
            cwd     = program.parent_path();
        }
        if (!fs::is_regular_file(program))
            throw Error("Program not found: " + program.u8string());
        entry      = a.value("stopOnEntry", false);
        auto dcb   = program;
        string ext = program.extension().string();
        for (auto &c : ext)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        bool remoteRun = a.contains("remote");
        if (ext == ".prg" || remoteRun) {
            auto dir =
                fs::temp_directory_path() / ("bgdi-dap-" + std::to_string(std::random_device{}()));
            if (!fs::create_directory(dir))
                throw Error("Cannot create session directory");
            temp = dir;
        }
        if (ext == ".prg") {
            dcb = temp / "program.dcb";
            Process compiler(cwd,
                             {tool(a, "compiler", "bgdc"), "-g", "-i",
                              program.parent_path().u8string(), "-i", cwd.u8string(), "-o",
                              dcb.u8string(), program.u8string()},
                             false);
            int code;
            output(compiler.collect(code));
            if (code || !fs::is_regular_file(dcb))
                throw Error("Compilation failed. See the debug console.");
        } else if (ext != ".dcb")
            throw Error("Expected a PRG source or a DCB compiled with -g");
        studio.enabled = a.value("bennuStudio", 0) == 1;
        if (remoteRun) {
            if (a.value("embedded", false))
                throw Error("The embedded Game Preview needs a local game");
            vm = std::make_unique<Process>(cwd, deploy(a.at("remote"), dcb, a), true);
        } else {
            std::vector<string> args{tool(a, "interpreter", "bgdi-debug"), "--debug",
                                     dcb.u8string()};
            for (auto &arg : a.value("args", Json::array()))
                args.push_back(arg.get<string>());
            if (studio.enabled && a.value("embedded", false))
                args.insert(args.begin() + 1, "--embedded");
            vm = std::make_unique<Process>(cwd, args, true);
        }
        handshake();
    }
    // Copy the project files and the DCB to the remote directory, then return
    // the ssh command that runs bgdi-debug there. Uploading finishes before
    // the first stop is awaited, so large assets do not count against it.
    std::vector<string> deploy(const Json &r, const fs::path &dcb, const Json &a) {
        remote             = {};
        remote.destination = r.at("ssh").get<string>();
        if (remote.destination.empty() || remote.destination.front() == '-')
            throw Error("remote.ssh must be a host or user@host");
        remote.command   = r.value("command", "ssh");
        remote.directory = r.value("directory", "");
        for (auto &option : r.value("options", Json::array()))
            remote.options.push_back(option.get<string>());
        // A bundled DCB name that cannot clash with the project's own files.
        const string name = ".bgdi-dap.dcb";
        auto stage        = temp / "stage";
        fs::create_directory(stage);
        fs::copy_file(dcb, stage / name, fs::copy_options::overwrite_existing);
        auto archive = temp / "upload.tar";
        std::vector<string> tar{"tar", "-cf", archive.u8string(), "-C", cwd.u8string()};
        for (auto &file : r.value("files", Json::array({"."}))) {
            auto path = file.get<string>();
            if (path.empty() || fs::u8path(path).is_absolute())
                throw Error("remote.files must be paths relative to cwd");
            tar.push_back(path);
        }
        tar.insert(tar.end(), {"-C", stage.u8string(), name});
#ifdef __APPLE__
        // Keep macOS resource forks out of the archive.
        SDL_SetEnvironmentVariable(SDL_GetEnvironment(), "COPYFILE_DISABLE", "1", true);
#endif
        int code;
        {
            Process archiver(cwd, tar, false);
            output(archiver.collect(code));
        }
        if (code)
            throw Error("Cannot archive the project files. See the debug console.");
        output("Uploading to " + remote.destination + "\n");
        // Without a directory, make a temporary one and remove it at the end.
        // Report it before extracting, so that a failed upload is removed too.
        const string upload = "if [ -n \"$1\" ]; then d=$1; mkdir -p -- \"$d\" || exit; else "
                              "t=${TMPDIR:-/tmp}; d=$(mktemp -d \"${t%/}/bgdi-dap.XXXXXX\") || exit; fi; "
                              "printf '@dir\\t%s\\n' \"$d\"; tar -xf - -C \"$d\"";
        string reply;
        {
            Process sender(cwd, remote.run(upload, {remote.directory}), false, archive);
            reply = sender.collect(code);
        }
        string directory;
        for (size_t start = 0; start < reply.size();) {
            auto end  = reply.find('\n', start);
            auto line = reply.substr(start, end - start);
            start     = end == string::npos ? reply.size() : end + 1;
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            if (line.rfind("@dir\t", 0) == 0)
                directory = line.substr(5);
            else if (!line.empty())
                output(line + "\n");
        }
        if (!directory.empty()) {
            remote.created   = remote.directory.empty();
            remote.directory = directory;
        }
        if (code || directory.empty())
            throw Error("Upload to " + remote.destination + " failed (" + std::to_string(code) +
                        "). See the debug console.");
        std::vector<string> params{directory, "env"};
        auto environment = r.value("env", Json::object());
        for (auto &[key, value] : environment.items())
            params.push_back(key + "=" + value.get<string>());
        params.insert(params.end(), {r.value("interpreter", "bgdi-debug"), "--debug", name});
        for (auto &arg : a.value("args", Json::array()))
            params.push_back(arg.get<string>());
        return remote.run("cd \"$1\" && shift && exec \"$@\"", params);
    }
    string resumeCommand(char mode) {
        string command(1, mode);
        command += '\t';
        for (auto &[path, lines] : points)
            for (auto &[line, id] : lines)
                command += std::to_string(line) + ":" + locations.at(path).at(line) + "\t";
        if (command.size() >= 65536)
            throw Error("Too many breakpoints for the interpreter");
        return command;
    }
    void resume(char mode) {
        vm->send(resumeCommand(mode));
        action = mode;
        state  = State::Running;
        invalidate();
    }
    void invalidate() {
        frameIds.clear();
        variables.clear();
        scopeLists.clear();
        handles.clear();
        references.clear();
    }
    Stop select(int pid) {
        auto snapshot = inspect("f " + std::to_string(pid));
        if (snapshot.selected != pid)
            throw Error("Process no longer available");
        return snapshot;
    }
    int context(const Json &a) const {
        if (!a.contains("frameId"))
            return stop.active;
        int frame = a.at("frameId");
        if (!frameIds.count(frame))
            throw Error("Unknown or expired frame");
        return frameIds.at(frame);
    }
    Json evaluate(const Json &a) {
        int pid = context(a);
        Stop other;
        if (pid != stop.active)
            other = select(pid);
        const auto &values = pid == stop.active ? stop.scopes : other.scopes;
        string expression  = a.at("expression");
        auto value         = dap::Expression(expression, &values).run();
        return {{"result", dap::display(value)}, {"variablesReference", 0}};
    }
    struct Target {
        int pid;
        string scope, name;
        string key() const {
            return std::to_string(scope == "global" ? 0 : pid) + ":" + scope + ":" + name;
        }
        string command(char mode) const {
            return string(1, mode) + "\t" + scope + "\t" + name + "\t";
        }
    };
    std::map<string, Target> targets;
    std::map<string, dap::Rule> dataRules;
    Target target(const Json &a) {
        string name = a.at("name");
        int ref     = a.value("variablesReference", 0);
        if (!ref) {
            int pid = context(a);
            Stop other;
            if (pid != stop.active)
                other = select(pid);
            string label;
            auto v = dap::lookup(pid == stop.active ? stop.scopes : other.scopes, name, label);
            if (v)
                return {pid, label, v->at("name")};
        } else {
            if (!references.count(ref))
                throw Error("Expired variable reference");
            auto &[pid, scope] = references.at(ref);
            for (const auto &v : variables.at(ref))
                if (dap::upper(v.at("name")) == dap::upper(name))
                    return {pid, scope, v.at("name")};
        }
        throw Error("Unknown variable: " + name);
    }
    Json edit(const Json &a) {
        if (!stop.fault.empty())
            throw Error("Cannot edit a faulted process");
        Target t = target(a);
        if (t.scope == "local")
            throw Error("Runtime locals are read-only");
        string value = a.at("value");
        if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
            value = Json::parse(value).get<string>();
        if (value.find_first_of("\r\n\t") != string::npos || value.find('\0') != string::npos)
            throw Error("Control characters are not supported");
        select(t.pid);
        auto updated = inspect(t.command('e') + value);
        stop.depth   = updated.depth;
        if (updated.rejected)
            throw Error("Invalid value or read-only variable");
        // All frames share the global scope. Keep live references coherent.
        auto &values = updated.scopes.at(t.scope);
        if (t.scope == "global" || t.pid == stop.active)
            stop.scopes[t.scope] = values;
        for (auto &[ref, owner] : references)
            if (owner.second == t.scope && (t.scope == "global" || owner.first == t.pid))
                variables[ref] = values;
        for (auto &v : values)
            if (v.at("name") == t.name)
                return {{"value", v.at("value")}, {"variablesReference", 0}};
        throw Error("Edited variable unavailable");
    }
    Json dataInfo(const Json &a) {
        try {
            auto t = target(a);
            targets.insert_or_assign(t.key(), t);
            return {{"dataId", t.key()},
                    {"description", t.scope + "." + t.name},
                    {"accessTypes", Json::array({"write"})},
                    {"canPersist", false}};
        } catch (const Error &e) {
            return {{"dataId", nullptr}, {"description", e.what()}};
        }
    }
    bool toggle(const string &id) {
        const auto &t = targets.at(id);
        select(t.scope == "global" ? stop.active : t.pid);
        auto updated = inspect(t.command('d'));
        stop.armed   = updated.armed;
        return !updated.rejected;
    }
    Json setDataBreakpoints(const Json &a) {
        if (!stop.fault.empty())
            throw Error("Cannot change watches after a fatal exception");
        std::map<string, dap::Rule> wanted;
        auto list    = a.value("breakpoints", Json::array());
        Json results = Json::array();
        for (auto &b : list) {
            string key = b.at("dataId");
            Json item  = {{"verified", false}};
            try {
                if (!targets.count(key))
                    throw Error("Request dataBreakpointInfo for this variable first");
                auto &t = targets.at(key);
                if (t.scope != "global" && !stop.processes.count(t.pid))
                    throw Error("Process has exited");
                if (b.value("accessType", "write") != "write")
                    throw Error("Only writes are supported");
                if (wanted.count(key))
                    throw Error("Duplicate data breakpoint");
                if (wanted.size() >= 32)
                    throw Error("The VM supports 32 data breakpoints");
                int id = dataRules.count(key) ? dataRules.at(key).id : nextId++;
                wanted.emplace(key, dap::Rule(id, b));
                item["id"] = id;
            } catch (const Error &e) {
                item["message"] = e.what();
            }
            results.push_back(item);
        }
        // DAP replaces the whole set. The VM toggles one typed location at a time.
        auto previous = stop.armed;
        for (auto &id : previous)
            if (!wanted.count(id) && targets.count(id))
                toggle(id);
        for (size_t i = 0; i < list.size(); ++i) {
            auto &item = results[i];
            if (!item.contains("id"))
                continue;
            string id = list[i].at("dataId");
            if (!stop.armed.count(id))
                toggle(id);
            if (stop.armed.count(id))
                item["verified"] = true;
            else {
                item["message"] = "VM rejected this data breakpoint";
                wanted.erase(id);
            }
        }
        dataRules = std::move(wanted);
        return {{"breakpoints", results}};
    }

    struct Hits {
        Json ids  = Json::array();
        bool data = false;
        string error;
    };
    Hits hits(bool backwards) {
        Hits result;
        auto test = [&](dap::Rule &rule, bool data) {
            try {
                if (!rule.matches(stop.scopes, backwards))
                    return;
                if (rule.logpoint) {
                    if (!backwards)
                        output(dap::interpolate(rule.log, &stop.scopes) + "\n");
                    return;
                }
            } catch (const std::exception &e) {
                result.error = "Breakpoint " + std::to_string(rule.id) + ": " + e.what();
                output(result.error + "\n");
                if (rule.logpoint)
                    return;
            }
            result.ids.push_back(rule.id);
            result.data |= data;
        };
        auto file = points.find(pathKey(stop.path));
        if (file != points.end() && file->second.count(stop.line))
            for (auto &rule : file->second.at(stop.line))
                test(rule, false);
        for (auto &key : stop.changed)
            if (dataRules.count(key))
                test(dataRules.at(key), true);
        return result;
    }
    void announce(const string &reason, const Hits &hit, const string &detail = {}) {
        state     = State::Stopped;
        Json info = {{"reason", reason}, {"threadId", stop.active}, {"allThreadsStopped", true}};
        if (!hit.ids.empty())
            info["hitBreakpointIds"] = hit.ids;
        if (!detail.empty())
            info["description"] = detail;
        if (!stop.fault.empty())
            info["text"] = stop.fault;
        pausePending = updating = false;
        event("stopped", info);
    }
    void stopped(bool initial) {
        if (!stop.fault.empty()) {
            if (breakOnFault)
                announce("exception", {}, stop.fault);
            else
                resume('c');
            return;
        }
        auto hit = hits(false);
        if (!hit.ids.empty())
            announce(hit.data ? "data breakpoint" : "breakpoint", hit, hit.error);
        else if (initial && entry)
            announce("entry", hit);
        else if (pausePending || (stop.manual && !updating))
            announce("pause", hit);
        else if (initial || updating) {
            updating = false;
            resume(action);
        } else if (stop.sourceHit || (!stop.stepTarget && !stop.changed.empty())) {
            // Preserve pending step-over/out targets across filtered stops.
            vm->send("r");
        } else
            announce("step", hit);
    }
    void reverse(const Json &request, const Json &a, bool until) {
        if (a.at("threadId") != stop.active)
            throw Error("Reverse the active process");
        if (!stop.fault.empty() || stop.depth < 2)
            throw Error("No earlier reversible statement in this process");
        Hits hit;
        do {
            auto prior = inspect("b");
            if (prior.blocked || prior.depth >= stop.depth)
                throw Error("VM refused to rewind");
            for (auto &[key, rule] : dataRules) {
                auto &t = targets.at(key);
                if (t.scope != "global" && t.pid != stop.active)
                    continue;
                string scope;
                auto name = t.scope + "." + t.name;
                auto old  = dap::lookup(stop.scopes, name, scope);
                auto now  = dap::lookup(prior.scopes, name, scope);
                if (old && now && *old != *now)
                    prior.changed.insert(key);
            }
            stop = std::move(prior);
            invalidate();
            hit = hits(true);
        } while (until && hit.ids.empty() && stop.depth > 1);
        answer(request);
        event("continued", {{"threadId", stop.active}, {"allThreadsContinued", true}});
        if (until && !hit.ids.empty())
            announce(hit.data ? "data breakpoint" : "breakpoint", hit, hit.error);
        else
            announce("step", {}, until ? "Start of reversible history" : "");
    }
    Json setBreakpoints(const Json &a) {
        auto file     = pathKey(a.at("source").at("path"));
        auto &current = points[file];
        Lines replacement;
        Json result = Json::array();
        for (auto &b : a.value("breakpoints", Json::array())) {
            int requested = b.at("line");
            if (requested < lineBase || requested > 16777215)
                throw Error("Invalid breakpoint line");
            int line  = requested - lineBase + 1;
            Json item = {{"verified", false}, {"line", requested}};
            try {
                if (!locations.count(file) || !locations.at(file).count(line))
                    throw Error("No executable statement at this location");
                size_t index = replacement.count(line) ? replacement.at(line).size() : 0;
                int id       = current.count(line) && index < current.at(line).size()
                                   ? current.at(line)[index].id
                                   : nextId++;
                dap::Rule rule(id, b);
                replacement[line].push_back(std::move(rule));
                item["verified"] = true;
                item["id"]       = id;
            } catch (const Error &e) {
                item["message"] = e.what();
            }
            result.push_back(item);
        }
        current.swap(replacement);
        try {
            resumeCommand('c');
            if (state == State::Running && !updating && !pausePending) {
                vm->send("p");
                updating = true;
            }
        } catch (...) {
            current.swap(replacement);
            throw;
        }
        return {{"breakpoints", result}};
    }
    Json stackTrace(const Json &a) {
        int thread = a.at("threadId");
        if (!stop.processes.count(thread))
            throw Error("Unknown process");
        Stop other;
        if (thread != stop.active)
            other = inspect("i " + std::to_string(thread));
        auto &stack = thread == stop.active ? stop.stack : other.stack;
        Json frames = Json::array();
        int start = std::max(0, a.value("startFrame", 0)), limit = a.value("levels", 0);
        for (int i = start; i < (int)stack.size() && (limit <= 0 || i - start < limit); ++i) {
            auto &f = stack[i];
            if (!handles.count(f.pid))
                handles[f.pid] = nextId++;
            int id       = handles.at(f.pid);
            frameIds[id] = f.pid;
            Json frame   = {{"id", id},
                            {"name", f.name},
                            {"line", f.line ? f.line + lineBase - 1 : 0},
                            {"column", columnBase}};
            if (!f.path.empty()) {
                auto path       = absolute(f.path);
                frame["source"] = {{"name", path.filename().u8string()}, {"path", path.u8string()}};
            }
            frames.push_back(frame);
        }
        return {{"stackFrames", frames}, {"totalFrames", stack.size()}};
    }
    Json scopes(int frame) {
        if (!frameIds.count(frame))
            throw Error("Unknown or expired frame");
        if (scopeLists.count(frame))
            return scopeLists.at(frame);
        int pid = frameIds.at(frame);
        Stop other;
        if (pid != stop.selected)
            other = inspect("f " + std::to_string(pid));
        const auto &selected = pid == stop.selected ? stop : other;
        if (selected.selected != pid)
            throw Error("Frame is no longer available");
        Json list = Json::array();
        for (auto &[name, values] : selected.scopes) {
            int id         = nextId++;
            variables[id]  = values;
            references[id] = {pid, name};
            list.push_back({{"name", name},
                            {"variablesReference", id},
                            {"namedVariables", values.size()},
                            {"expensive", false}});
        }
        return scopeLists[frame] = {{"scopes", list}};
    }

  public:
    ~Session() {
        cleanup();
    }
    bool running() const {
        return state == State::Running;
    }
    void flushStudio() {
        if (!studio.batch.empty()) {
            event("bennu/telemetry", {{"records", std::move(studio.batch)}});
            studio.batch = Json::array();
            studio.bytes = 0;
        }
    }
    void poll() {
        try {
            string line;
            for (int i = 0; i < 512; ++i) {
                if (!vm->line(line)) {
                    flushStudio();
                    int code;
                    if (vm->exited(code))
                        finish(code);
                    return;
                }
                if (studio.batch.size() >= 64 || studio.bytes >= 262144)
                    flushStudio();
                if (record(line)) {
                    stop     = std::move(incoming);
                    incoming = {};
                    if (studio.enabled) {
                        flushStudio();
                        if (entry && stop.fault.empty())
                            inspect("l");
                        state         = State::Stopped;
                        string reason = !stop.fault.empty()     ? "exception"
                                        : stop.manual           ? "pause"
                                        : stop.sourceHit        ? "breakpoint"
                                        : !stop.changed.empty() ? "data breakpoint"
                                        : entry                 ? "entry"
                                                                : "step";
                        entry         = false;
                        event("stopped", {{"threadId", stop.active},
                                          {"reason", reason},
                                          {"text", stop.fault},
                                          {"allThreadsStopped", true},
                                          {"bennu", std::move(studio.view)}});
                        studio.view = Json::object();
                    } else
                        stopped(false);
                    return;
                }
            }
        } catch (const std::exception &e) {
            output(string(e.what()) + "\n");
            finish(1);
        }
    }
    bool request(const Json &r) {
        string cmd = r.at("command");
        try {
            Json a = r.value("arguments", Json::object()), body = Json::object();
            if (cmd == "initialize") {
                if (state != State::Initial)
                    throw Error("Already initialized");
                lineBase   = a.value("linesStartAt1", true);
                columnBase = a.value("columnsStartAt1", true);
                state      = State::Ready;
                body       = {{"bennuStudio", 1},
                              {"supportsConfigurationDoneRequest", true},
                              {"supportsTerminateRequest", true},
                              {"supportTerminateDebuggee", true},
                              {"supportsConditionalBreakpoints", true},
                              {"supportsHitConditionalBreakpoints", true},
                              {"supportsLogPoints", true},
                              {"supportsDataBreakpoints", true},
                              {"supportsSetVariable", true},
                              {"supportsEvaluateForHovers", true},
                              {"supportsStepBack", true},
                              {"supportsExceptionInfoRequest", true},
                              {"exceptionBreakpointFilters",
                               Json::array({{{"filter", "runtime"},
                                             {"label", "BennuGD runtime errors"},
                                             {"default", true}}})}};
            } else if (cmd == "disconnect" || cmd == "terminate") {
                answer(r);
                // An attached game runs on after a disconnect unless asked to end.
                bool end = cmd == "terminate" || !attached || a.value("terminateDebuggee", false);
                if (vm && end && attached) {
                    try {
                        vm->send("q");
                    } catch (const std::exception &) {
                    }
                }
                if (vm && end)
                    finish(0);
                else if (vm) {
                    vm.reset();
                    state = State::Finished;
                    event("terminated");
                }
                return cmd == "disconnect";
            } else if (cmd == "launch" || cmd == "attach") {
                if (cmd == "launch")
                    launch(a);
                else
                    attach(a);
                answer(r);
                event("initialized");
                return false;
            } else if (!vm)
                throw Error("No active debug session");
            else if (studio.enabled) {
                if (cmd == "configurationDone" && state == State::Configuring)
                    state = State::Running;
                else if (cmd == "pause") {
                    // A breakpoint may win the race with a manual pause.
                    if (state == State::Running)
                        vm->send("p");
                } else if (cmd == "setBreakpoints")
                    body = setBreakpoints(a);
                else if (state != State::Stopped)
                    throw Error("Wait for a stopped event");
                else if (cmd == "bennu/resourceChunk")
                    vm->send("x " + a.at("hex").get<string>());
                else {
                    auto input = studio.command(cmd, a);
                    if (input.find_first_of("csoun") == 0)
                        input += resumeCommand(input.front()).substr(1);
                    vm->send(input);
                    state = State::Running;
                    if (cmd == "continue")
                        body["allThreadsContinued"] = true;
                }
            } else if (cmd == "setBreakpoints")
                body = setBreakpoints(a);
            else if (cmd == "setExceptionBreakpoints") {
                breakOnFault = false;
                Json filters = Json::array();
                for (auto &filter : a.at("filters")) {
                    bool valid = filter == "runtime";
                    breakOnFault |= valid;
                    filters.push_back({{"verified", valid}});
                }
                body = {{"breakpoints", filters}};
            } else if (cmd == "setDataBreakpoints" &&
                       (state == State::Stopped || state == State::Configuring))
                body = setDataBreakpoints(a);
            else if (cmd == "dataBreakpointInfo" &&
                     (state == State::Stopped || state == State::Configuring))
                body = dataInfo(a);
            else if (cmd == "configurationDone") {
                if (state != State::Configuring)
                    throw Error("Unexpected configurationDone");
                answer(r);
                try {
                    stopped(true);
                } catch (const Error &e) {
                    output(string(e.what()) + "\n");
                    finish(1);
                }
                return false;
            } else if (cmd == "threads") {
                Json threads = Json::array();
                for (auto &[pid, name] : stop.processes)
                    threads.push_back(
                        {{"id", pid}, {"name", name + " (" + std::to_string(pid) + ")"}});
                body = {{"threads", threads}};
            } else if (cmd == "pause") {
                if (!running())
                    throw Error("Program is not running");
                if (!pausePending && !updating)
                    vm->send("p");
                pausePending = true;
            } else if (state != State::Stopped)
                throw Error("Program must be stopped");
            else if (cmd == "evaluate")
                body = evaluate(a);
            else if (cmd == "setVariable")
                body = edit(a);
            else if (cmd == "stepBack" || cmd == "reverseContinue") {
                reverse(r, a, cmd == "reverseContinue");
                return false;
            } else if (cmd == "exceptionInfo") {
                if (stop.fault.empty() || a.at("threadId") != stop.active)
                    throw Error("No runtime exception in this process");
                string trace;
                for (auto &frame : stop.stack)
                    trace +=
                        frame.name + " at " + frame.path + ":" + std::to_string(frame.line) + "\n";
                body = {{"exceptionId", "BennuGD.RuntimeError"},
                        {"description", stop.fault},
                        {"breakMode", "unhandled"},
                        {"details",
                         {{"message", stop.fault},
                          {"typeName", "RuntimeError"},
                          {"stackTrace", trace}}}};
            } else if (cmd == "stackTrace")
                body = stackTrace(a);
            else if (cmd == "scopes")
                body = scopes(a.at("frameId"));
            else if (cmd == "variables") {
                int ref = a.at("variablesReference");
                if (!variables.count(ref))
                    throw Error("Unknown or expired variable reference");
                body = {{"variables", variables.at(ref)}};
            } else if (cmd == "continue" || cmd == "next" || cmd == "stepIn" || cmd == "stepOut") {
                if (cmd != "continue" && a.at("threadId") != stop.active)
                    throw Error("Step the active process");
                resume(cmd == "continue" ? 'c' : cmd == "next" ? 'o' : cmd == "stepIn" ? 's' : 'u');
                if (cmd == "continue")
                    body["allThreadsContinued"] = true;
                answer(r, body);
                event("continued", {{"threadId", stop.active}, {"allThreadsContinued", true}});
                return false;
            } else
                throw Error("Unsupported request: " + cmd);
            answer(r, body);
        } catch (const std::exception &e) {
            if ((cmd == "launch" || cmd == "attach") && state == State::Ready) {
                cleanup();
                locations.clear();
                sourcePaths.clear();
                incoming = {};
            }
            answer(r, Json::object(), e.what());
        }
        return false;
    }
};
