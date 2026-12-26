#pragma once
// --listen: serve the --debug protocol on a TCP connection instead of the
// standard streams, so that bgdi-dap can attach to a game started elsewhere.
//
// While a debugger is attached, stdin, stdout and stderr are the connection,
// so records, commands and game output keep the exact format they have on a
// pipe. When the connection closes the game detaches: it drops breakpoints,
// runs on and listens again. Meanwhile game output goes to the original
// stdout and stderr, with the @dbg records filtered out. A new connection
// pauses the game at the next statement, which sends the debugger a stop.
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static char listen_host[256], listen_port[8];
static int listen_socket = -1, listen_out = -1, listen_err = -1, listen_null = -1;
static int listen_relay = -1, listen_detached;

static int listen_open(int quiet) {
  struct addrinfo hints, *list = NULL, *it;
  memset(&hints, 0, sizeof hints);
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE | AI_NUMERICSERV;
  int status = getaddrinfo(listen_host, listen_port, &hints, &list);
  if (status) {
    fprintf(stderr, "--listen: %s: %s\n", listen_host, gai_strerror(status));
    return 0;
  }
  for (it = list; it; it = it->ai_next) {
    int one = 1;
    listen_socket = socket(it->ai_family, it->ai_socktype, it->ai_protocol);
    if (listen_socket < 0)
      continue;
    setsockopt(listen_socket, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (!bind(listen_socket, it->ai_addr, it->ai_addrlen) && !listen(listen_socket, 1))
      break;
    close(listen_socket);
    listen_socket = -1;
  }
  freeaddrinfo(list);
  if (listen_socket < 0) {
    fprintf(stderr, "--listen: cannot listen on %s:%s: %s\n", listen_host,
            listen_port, strerror(errno));
    return 0;
  }
  // Keep the bound port, which differs from the request for port 0, so a
  // debugger finds the game on the same port after it detaches.
  struct sockaddr_storage bound;
  socklen_t size = sizeof bound;
  if (!getsockname(listen_socket, (struct sockaddr *)&bound, &size))
    snprintf(listen_port, sizeof listen_port, "%u",
             ntohs(bound.ss_family == AF_INET6
                       ? ((struct sockaddr_in6 *)&bound)->sin6_port
                       : ((struct sockaddr_in *)&bound)->sin_port));
  if (!quiet)
    fprintf(stderr, "bgdi-debug: waiting for a debugger on %s:%s\n",
            listen_host, listen_port);
  return 1;
}

// Use a connection as stdin, stdout and stderr. The listener closes, so the
// game serves one debugger at a time.
static int listen_use(int client) {
  int one = 1, flags = fcntl(client, F_GETFL, 0);
  // BSD sockets inherit O_NONBLOCK from a non-blocking listener.
  fcntl(client, F_SETFL, flags & ~O_NONBLOCK);
  setsockopt(client, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
  close(listen_socket);
  listen_socket = -1;
  fflush(stdout);
  fflush(stderr);
  if (dup2(client, 0) < 0 || dup2(client, 1) < 0 || dup2(client, 2) < 0) {
    fprintf(stderr, "--listen: cannot use the connection: %s\n", strerror(errno));
    exit(1);
  }
  if (client > 2)
    close(client);
  clearerr(stdin);
  clearerr(stdout);
  listen_detached = 0;
  return 1;
}

// Copy detached output to the original stdout without the @dbg records.
static void *listen_filter(void *data) {
  static const char tag[] = "@dbg\t";
  int input = (int)(intptr_t)data, drop = 0, start = 1;
  char bytes[4096], out[4096 + 8], line[8];
  size_t held = 0;
  for (;;) {
    ssize_t n = read(input, bytes, sizeof bytes);
    if (n < 0 && errno == EINTR)
      continue;
    if (n <= 0)
      return NULL;
    size_t used = 0;
    for (ssize_t i = 0; i < n; ++i) {
      char c = bytes[i];
      // Hold the start of each line until it can be told apart from a record.
      if (start) {
        line[held++] = c;
        if (held < sizeof tag - 1 && c != '\n' && !memcmp(line, tag, held))
          continue;
        drop = held == sizeof tag - 1 && !memcmp(line, tag, held);
        if (!drop) {
          memcpy(out + used, line, held);
          used += held;
        }
        held = 0;
      } else if (!drop)
        out[used++] = c;
      start = c == '\n';
    }
    for (size_t pos = 0; pos < used;) {
      ssize_t w = write(listen_out, out + pos, used - pos);
      if (w < 0 && errno == EINTR)
        continue;
      if (w <= 0)
        return NULL;
      pos += (size_t)w;
    }
  }
}

// Point the standard streams back at the original ones, through the filter.
static void listen_release(void) {
  if (listen_relay < 0) {
    int ends[2];
    pthread_t thread;
    if (pipe(ends) ||
        pthread_create(&thread, NULL, listen_filter, (void *)(intptr_t)ends[0])) {
      fprintf(stderr, "--listen: cannot filter the game output\n");
      exit(1);
    }
    pthread_detach(thread);
    listen_relay = ends[1];
  }
  // Pending output belonged to the old connection.
  fflush(stdout);
  fflush(stderr);
  dup2(listen_null, 0);
  dup2(listen_relay, 1);
  dup2(listen_err, 2);
  clearerr(stdin);
  clearerr(stdout);
  clearerr(stderr);
  listen_detached = 1;
}

static int listen_reopen(void) {
  if (!listen_open(0))
    return 0;
  fcntl(listen_socket, F_SETFL, fcntl(listen_socket, F_GETFL, 0) | O_NONBLOCK);
  return 1;
}

// The debugger is gone. Returns 0 without --listen, so the caller exits.
int editor_detach(void) {
  if (listen_out < 0)
    return 0;
  if (listen_detached)
    return 1;
  listen_release();
  fprintf(stderr, "bgdi-debug: debugger detached\n");
  if (!listen_reopen())
    fprintf(stderr, "bgdi-debug: the game runs on without a debugger\n");
  return 1;
}

int editor_detached(void) {
  return listen_detached;
}

// While detached: 1 when a debugger has just connected.
int editor_accept(void) {
  if (listen_socket < 0)
    return 0;
  int client = accept(listen_socket, NULL, NULL);
  return client >= 0 && listen_use(client);
}

// Accepts PORT, HOST:PORT and [IPV6]:PORT. Port 0 picks a free port. With
// wait the game starts once a debugger connects, otherwise it starts detached.
static int editor_listen(const char *spec, int wait) {
  const char *port = spec, *colon = strrchr(spec, ':');
  strcpy(listen_host, "127.0.0.1");
  if (colon) {
    const char *start = spec, *end = colon;
    if (*start == '[' && end > start && end[-1] == ']')
      ++start, --end;
    if (end - start <= 0 || end - start >= (long)sizeof listen_host) {
      fprintf(stderr, "--listen: invalid host in %s\n", spec);
      return 0;
    }
    memcpy(listen_host, start, end - start);
    listen_host[end - start] = 0;
    port = colon + 1;
  }
  char *rest;
  long number = strtol(port, &rest, 10);
  if (!*port || *rest || number < 0 || number > 65535) {
    fprintf(stderr, "--listen: invalid port in %s\n", spec);
    return 0;
  }
  snprintf(listen_port, sizeof listen_port, "%ld", number);
  listen_null = open("/dev/null", O_RDWR);
  listen_out = dup(1);
  listen_err = dup(2);
  if (listen_null < 0 || listen_out < 0 || listen_err < 0) {
    fprintf(stderr, "--listen: %s\n", strerror(errno));
    return 0;
  }
  // A closed connection must reach the game as EOF, not SIGPIPE.
  signal(SIGPIPE, SIG_IGN);
  if (!wait) {
    listen_release();
    return listen_reopen();
  }
  if (!listen_open(0))
    return 0;
  int client;
  do
    client = accept(listen_socket, NULL, NULL);
  while (client < 0 && errno == EINTR);
  if (client < 0) {
    fprintf(stderr, "--listen: accept failed: %s\n", strerror(errno));
    return 0;
  }
  return listen_use(client);
}
