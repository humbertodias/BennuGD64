#pragma once
#include "process.h"
#include <cctype>
#include <chrono>
#include <iostream>
#include <map>
#include <memory>
#include <nlohmann/json.hpp>
#include <random>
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
    std::map<int, string> processes;
    std::vector<Frame> stack;
    std::map<string, Json> scopes;
};

class Session {
    enum class State { Initial, Ready, Configuring, Running, Stopped, Finished };
    State state  = State::Initial;
    int sequence = 1, nextId = 1, lineBase = 1, columnBase = 1;
    fs::path cwd, temp;
    std::unique_ptr<Process> vm;
    Stop stop, incoming;
    // Keep the exact path from the DCB for arming breakpoints. IDE paths can be absolute.
    std::map<string, string> sourcePaths;
    std::map<string, std::map<int, string>> locations;
    std::map<string, std::map<int, int>> points;
    std::map<int, int> frameIds;
    std::map<int, Json> variables, scopeLists;
    std::map<int, int> handles;
    bool entry = false, pausePending = false, updating = false;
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
        if (!temp.empty()) {
            std::error_code ec;
            fs::remove(temp / "program.dcb", ec);
            fs::remove(temp, ec);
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
        auto end   = text.find('\t', 5);
        string tag = text.substr(5, end - 5);
        if (tag == "E")
            return true;
        if (tag == "M")
            incoming.manual = true;
        if (end == string::npos)
            return false;
        if (tag != "P" && tag != "F" && tag != "C" && tag != "V" && tag != "B" && tag != "FAULT" &&
            tag != "LINE")
            return false;
        std::vector<string> fields;
        for (size_t start = end + 1;; start = end + 1) {
            end = text.find('\t', start);
            fields.push_back(text.substr(start, end - start));
            if (end == string::npos)
                break;
        }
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
            incoming.scopes[fields[0]].push_back(
                {{"name", fields[1]}, {"value", fields[2]}, {"variablesReference", 0}});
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
        if (ext == ".prg") {
            auto dir =
                fs::temp_directory_path() / ("bgdi-dap-" + std::to_string(std::random_device{}()));
            if (!fs::create_directory(dir))
                throw Error("Cannot create session directory");
            temp = dir;
            dcb  = temp / "program.dcb";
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
        std::vector<string> args{tool(a, "interpreter", "bgdi"), "--debug", dcb.u8string()};
        for (auto &arg : a.value("args", Json::array()))
            args.push_back(arg.get<string>());
        vm   = std::make_unique<Process>(cwd, args, true);
        stop = inspect();
        if (stop.fault.empty())
            inspect("l");
        state = State::Configuring;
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
        frameIds.clear();
        variables.clear();
        scopeLists.clear();
        handles.clear();
    }
    int breakpoint() const {
        auto it = points.find(pathKey(stop.path));
        if (it == points.end())
            return 0;
        auto line = it->second.find(stop.line);
        return line == it->second.end() ? 0 : line->second;
    }
    void stopped(bool initial) {
        int hit = breakpoint();
        if (stop.fault.empty() && !hit && !pausePending &&
            ((initial && !entry) || (updating && stop.manual))) {
            updating = false;
            resume(action);
            return;
        }
        state         = State::Stopped;
        string reason = !stop.fault.empty() ? "exception"
                        : hit               ? "breakpoint"
                        : initial           ? "entry"
                        : stop.manual       ? "pause"
                                            : "step";
        Json info = {{"reason", reason}, {"threadId", stop.active}, {"allThreadsStopped", true}};
        if (hit)
            info["hitBreakpointIds"] = Json::array({hit});
        if (!stop.fault.empty())
            info["text"] = stop.fault;
        pausePending = updating = false;
        event("stopped", info);
    }
    Json setBreakpoints(const Json &a) {
        auto file     = pathKey(a.at("source").at("path"));
        auto &current = points[file];
        std::map<int, int> replacement;
        Json result = Json::array();
        for (auto &b : a.value("breakpoints", Json::array())) {
            int requested = b.at("line");
            if (requested < lineBase || requested > 16777215)
                throw Error("Invalid breakpoint line");
            int line  = requested - lineBase + 1;
            Json item = {{"verified", false}, {"line", requested}};
            if (b.contains("condition") || b.contains("logMessage") || b.contains("hitCondition"))
                item["message"] = "Only unconditional line breakpoints are supported";
            else if (!locations.count(file) || !locations.at(file).count(line))
                item["message"] = "No executable statement at this location";
            else {
                int id            = replacement.count(line) ? replacement.at(line)
                                    : current.count(line)   ? current.at(line)
                                                            : nextId++;
                replacement[line] = id;
                item["verified"]  = true;
                item["id"]        = id;
            }
            result.push_back(item);
        }
        if (current != replacement) {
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
            int id        = nextId++;
            variables[id] = values;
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
    void poll() {
        try {
            string line;
            for (int i = 0; i < 512; ++i) {
                if (!vm->line(line)) {
                    int code;
                    if (vm->exited(code))
                        finish(code);
                    return;
                }
                if (record(line)) {
                    stop     = std::move(incoming);
                    incoming = {};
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
                body       = {{"supportsConfigurationDoneRequest", true},
                              {"supportsTerminateRequest", true}};
            } else if (cmd == "disconnect" || cmd == "terminate") {
                answer(r);
                if (vm)
                    finish(0);
                return cmd == "disconnect";
            } else if (cmd == "launch") {
                launch(a);
                answer(r);
                event("initialized");
                return false;
            } else if (!vm)
                throw Error("No active debug session");
            else if (cmd == "setBreakpoints")
                body = setBreakpoints(a);
            else if (cmd == "setExceptionBreakpoints")
                body = {{"breakpoints", Json::array()}};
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
            else if (cmd == "stackTrace")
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
            if (cmd == "launch" && state == State::Ready) {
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
