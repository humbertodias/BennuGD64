#include BENNUGD_GIT_HEADER
#include "session.h"
#include <charconv>
#include <condition_variable>
#include <mutex>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#else
#include <csignal>
#endif

// A DAP packet is a byte count, a blank line and a UTF-8 JSON object.
static bool receive(Json &packet) {
    string line;
    size_t length = 0;
    while (std::getline(std::cin, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            break;
        if (line.rfind("Content-Length:", 0) == 0) {
            auto pos = line.find_first_not_of(" \t", 15);
            if (pos == string::npos || length)
                throw Error("Invalid Content-Length");
            const char *end = line.data() + line.size();
            auto result     = std::from_chars(line.data() + pos, end, length);
            if (result.ec != std::errc{} || result.ptr != end || !length || length > 16777216)
                throw Error("Invalid Content-Length");
        }
    }
    if (!std::cin)
        return false;
    if (!length)
        throw Error("Missing Content-Length");
    string data(length, '\0');
    if (!std::cin.read(data.data(), length))
        throw Error("Truncated request");
    packet = Json::parse(data);
    return true;
}

int main(int argc, char **argv) {
    if (argc > 1) {
        string arg = argv[1];
        if (argc == 2 && (arg == "-v" || arg == "--version")) {
            std::cout << "bgdi-dap " BENNUGD_VERSION "\n";
            return 0;
        }
        std::cerr << "Usage: bgdi-dap [-v|--version]\nDebug Adapter Protocol over standard input and output. "
                     "Send a launch request with a .prg or debug .dcb program, or an attach\n"
                     "request with the port of a game started with bgdi-debug --debug --listen.\n";
        return arg == "--help" ? 0 : 2;
    }
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#else
    std::signal(SIGPIPE, SIG_IGN);
#endif
    std::cin.tie(nullptr);
    Session session;
    std::mutex mutex;
    std::condition_variable changed;
    bool done = false;
    // Keep draining the VM while the client is idle. Only one thread at a
    // time accesses the VM pipes, session handles and DAP sequence counter.
    std::thread monitor([&] {
        std::unique_lock lock(mutex);
        for (;;) {
            changed.wait(lock, [&] { return done || session.running(); });
            if (done)
                return;
            session.poll();
            if (session.running())
                changed.wait_for(lock, 2ms);
        }
    });
    int result = 0;
    try {
        Json request;
        while (receive(request)) {
            if (request.value("type", "") != "request")
                continue;
            std::lock_guard lock(mutex);
            if (session.request(request))
                break;
            changed.notify_all();
        }
    } catch (const std::exception &e) {
        std::cerr << "bgdi-dap: " << e.what() << '\n';
        result = 1;
    }
    {
        std::lock_guard lock(mutex);
        done = true;
    }
    changed.notify_all();
    monitor.join();
    return result;
}
