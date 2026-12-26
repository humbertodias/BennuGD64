#pragma once
#include "process.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <thread>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

using namespace std::chrono_literals;

// attach: the --debug protocol of a bgdi-debug started with --listen. The game
// waits for the first connection, so a refused connection is retried for a
// few seconds to let a game that has just been started open its port.
class Connection : public Channel {
#ifdef _WIN32
    using Socket = SOCKET;
    static constexpr Socket invalid = INVALID_SOCKET;
    static int lastError() {
        return WSAGetLastError();
    }
    static bool pending(int error) {
        return error == WSAEWOULDBLOCK || error == WSAEINPROGRESS;
    }
    static void closeSocket(Socket s) {
        closesocket(s);
    }
    static void nonblocking(Socket s) {
        u_long on = 1;
        ioctlsocket(s, FIONBIO, &on);
    }
    static int nfds(Socket) {
        return 0;
    }
    static constexpr int sendFlags = 0;
    struct Startup {
        bool ok;
        Startup() {
            WSADATA data;
            ok = WSAStartup(MAKEWORD(2, 2), &data) == 0;
        }
        ~Startup() {
            if (ok)
                WSACleanup();
        }
    };
#else
    using Socket = int;
    static constexpr Socket invalid = -1;
    static int lastError() {
        return errno;
    }
    static bool pending(int error) {
        return error == EAGAIN || error == EWOULDBLOCK || error == EINPROGRESS || error == EINTR;
    }
    static void closeSocket(Socket s) {
        close(s);
    }
    static void nonblocking(Socket s) {
        fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK);
    }
    static int nfds(Socket s) {
        return s + 1;
    }
#ifdef MSG_NOSIGNAL
    static constexpr int sendFlags = MSG_NOSIGNAL;
#else
    static constexpr int sendFlags = 0;
#endif
#endif
    Socket socket_ = invalid;
    bool closed_   = false;

    // 1 ready, 0 timeout, -1 error.
    static int wait(Socket s, bool writable, int milliseconds) {
        fd_set set, errors;
        FD_ZERO(&set);
        FD_ZERO(&errors);
        FD_SET(s, &set);
        FD_SET(s, &errors);
        timeval tv{milliseconds / 1000, (milliseconds % 1000) * 1000};
        int r = select(nfds(s), writable ? nullptr : &set, writable ? &set : nullptr, &errors, &tv);
        return r < 0 ? -1 : r > 0 ? 1 : 0;
    }
    static string describe(int error) {
#ifdef _WIN32
        return "socket error " + std::to_string(error);
#else
        return std::strerror(error);
#endif
    }
    // One non-blocking connect to each address, bounded by the deadline.
    static Socket open(const addrinfo *list, std::chrono::steady_clock::time_point deadline,
                       int &error) {
        for (auto *it = list; it; it = it->ai_next) {
            Socket s = ::socket(it->ai_family, it->ai_socktype, it->ai_protocol);
            if (s == invalid) {
                error = lastError();
                continue;
            }
            nonblocking(s);
            if (::connect(s, it->ai_addr, static_cast<int>(it->ai_addrlen)) == 0)
                return s;
            error = lastError();
            if (pending(error)) {
                auto left = std::chrono::duration_cast<std::chrono::milliseconds>(
                                deadline - std::chrono::steady_clock::now())
                                .count();
                if (wait(s, true, static_cast<int>(std::max<long long>(left, 1))) > 0) {
                    int value = 0;
                    socklen_t size = sizeof value;
                    getsockopt(s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&value), &size);
                    if (!value)
                        return s;
                    error = value;
                } else
                    error = 0;
            }
            closeSocket(s);
        }
        return invalid;
    }

  protected:
    size_t read(char *data, size_t size, bool &closed) override {
        if (closed_) {
            closed = true;
            return 0;
        }
        auto n = ::recv(socket_, data, static_cast<int>(size), 0);
        if (n > 0)
            return static_cast<size_t>(n);
        if (n < 0 && pending(lastError()))
            return 0;
        closed = closed_ = true;
        return 0;
    }
    void write(const string &line) override {
        for (size_t pos = 0; pos < line.size();) {
            auto n = ::send(socket_, line.data() + pos, static_cast<int>(line.size() - pos),
                            sendFlags);
            if (n > 0) {
                pos += static_cast<size_t>(n);
                continue;
            }
            if (n < 0 && pending(lastError()) && wait(socket_, true, 15000) > 0)
                continue;
            closed_ = true;
            throw Error("Debugger connection closed");
        }
    }

  public:
    Connection(const string &host, int port, std::chrono::milliseconds retry = 5s) {
#ifdef _WIN32
        static Startup startup;
        if (!startup.ok)
            throw Error("Cannot start Windows sockets");
#endif
        addrinfo hints{}, *list = nullptr;
        hints.ai_family   = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
#ifdef AI_NUMERICSERV
        // The service is always a number. Older MinGW headers lack the flag.
        hints.ai_flags = AI_NUMERICSERV;
#endif
        string service    = std::to_string(port);
        if (int status = getaddrinfo(host.c_str(), service.c_str(), &hints, &list))
            throw Error("Cannot resolve " + host + ": " + gai_strerror(status));
        auto deadline = std::chrono::steady_clock::now() + retry;
        int error     = 0;
        for (;;) {
            socket_ = open(list, deadline, error);
            if (socket_ != invalid || std::chrono::steady_clock::now() >= deadline)
                break;
            std::this_thread::sleep_for(100ms);
        }
        freeaddrinfo(list);
        if (socket_ == invalid)
            throw Error("Cannot connect to " + host + ":" + service +
                        (error ? ": " + describe(error) : string(": timed out")) +
                        ". Start the game with bgdi-debug --debug --listen " + service);
        int one = 1;
        setsockopt(socket_, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char *>(&one),
                   sizeof one);
#ifdef SO_NOSIGPIPE
        setsockopt(socket_, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof one);
#endif
    }
    Connection(const Connection &)            = delete;
    Connection &operator=(const Connection &) = delete;
    ~Connection() override {
        closeSocket(socket_);
    }
    // The game's exit code does not travel over the connection.
    bool exited(int &code) override {
        if (!closed_)
            return false;
        code = 0;
        return true;
    }
};
