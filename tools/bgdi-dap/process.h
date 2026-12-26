#pragma once
#include <SDL3/SDL.h>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using std::string;
using Error = std::runtime_error;

// The bgdi-debug --debug protocol: one command per line in, one record or
// line of game output per line out. Reads never block.
class Channel {
    string buffer;

  protected:
    // Bytes available now, or 0. Sets closed at the end of the stream.
    virtual size_t read(char *data, size_t size, bool &closed) = 0;
    virtual void write(const string &data)                     = 0;

  public:
    virtual ~Channel() = default;
    // True once the interpreter is gone, with its exit code when known.
    virtual bool exited(int &code) = 0;
    void send(const string &command) {
        if (command.size() >= (command.rfind("z ", 0) == 0 ? 589823u : 65536u) ||
            command.find_first_of("\r\n") != string::npos)
            throw Error("Invalid or oversized debugger command");
        write(command + "\n");
    }
    bool line(string &out) {
        auto end = buffer.find('\n');
        if (end == string::npos) {
            char bytes[16384];
            bool closed = false;
            auto n      = read(bytes, sizeof bytes, closed);
            if (!n) {
                if (closed && !buffer.empty()) {
                    out.swap(buffer);
                    buffer.clear();
                    return true;
                }
                return false;
            }
            buffer.append(bytes, n);
            end = buffer.find('\n');
            if (end == string::npos) {
                if (buffer.size() > 8388608)
                    throw Error("Oversized runtime record");
                return false;
            }
        }
        out = buffer.substr(0, end);
        buffer.erase(0, end + 1);
        if (!out.empty() && out.back() == '\r')
            out.pop_back();
        return true;
    }
};

// SDL spawns argv directly, so spaces and shell characters in paths are literal.
// A non-interactive process can read its standard input from a file.
class Process : public Channel {
    SDL_Process *child = nullptr;

  protected:
    size_t read(char *data, size_t size, bool &closed) override {
        auto *output = SDL_GetProcessOutput(child);
        auto n       = SDL_ReadIO(output, data, size);
        closed       = !n && SDL_GetIOStatus(output) == SDL_IO_STATUS_EOF;
        return n;
    }
    void write(const string &line) override {
        auto *input = SDL_GetProcessInput(child);
        for (size_t pos = 0; pos < line.size();) {
            auto n = SDL_WriteIO(input, line.data() + pos, line.size() - pos);
            if (!n)
                throw Error("Debugger input closed");
            pos += n;
        }
    }

  public:
    Process(const fs::path &cwd, const std::vector<string> &args, bool interactive,
            const fs::path &input = {}) {
        std::vector<const char *> argv;
        for (const auto &arg : args)
            argv.push_back(arg.c_str());
        argv.push_back(nullptr);
        auto props = SDL_CreateProperties();
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, argv.data());
        SDL_SetStringProperty(props, SDL_PROP_PROCESS_CREATE_WORKING_DIRECTORY_STRING,
                              cwd.u8string().c_str());
        SDL_IOStream *source = nullptr;
        if (!input.empty()) {
            source = SDL_IOFromFile(input.u8string().c_str(), "rb");
            if (!source) {
                SDL_DestroyProperties(props);
                throw Error("Cannot read " + input.u8string() + ": " + SDL_GetError());
            }
            SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_POINTER, source);
        }
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER,
                              source        ? SDL_PROCESS_STDIO_REDIRECT
                              : interactive ? SDL_PROCESS_STDIO_APP
                                            : SDL_PROCESS_STDIO_NULL);
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
        SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true);
        child = SDL_CreateProcessWithProperties(props);
        SDL_DestroyProperties(props);
        // The child has its own copy of a redirected stream.
        if (source)
            SDL_CloseIO(source);
        if (!child)
            throw Error("Cannot launch " + args.front() + ": " + SDL_GetError());
    }
    Process(const Process &)            = delete;
    Process &operator=(const Process &) = delete;
    ~Process() override {
        if (!SDL_WaitProcess(child, false, nullptr)) {
            SDL_KillProcess(child, true);
            SDL_WaitProcess(child, true, nullptr);
        }
        SDL_DestroyProcess(child);
    }
    bool exited(int &code) override {
        return SDL_WaitProcess(child, false, &code);
    }
    string collect(int &code) {
        size_t size = 0;
        auto *data  = static_cast<char *>(SDL_ReadProcess(child, &size, &code));
        if (!data)
            return {};
        string result(data, size);
        SDL_free(data);
        return result;
    }
};
