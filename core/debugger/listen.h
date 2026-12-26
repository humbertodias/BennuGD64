#pragma once
// --listen: serve the --debug protocol on one TCP connection instead of the
// standard streams, so that bgdi-dap can attach to a game started elsewhere.
// The interpreter waits for the connection before it starts the game, then
// moves stdin, stdout and stderr onto it. Records, commands and game output
// keep the exact format they have on a pipe.
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

// Accepts PORT, HOST:PORT and [IPV6]:PORT. Port 0 picks a free port.
static int editor_listen(const char *spec) {
  char host[256] = "127.0.0.1";
  const char *port = spec, *colon = strrchr(spec, ':');
  if (colon) {
    const char *start = spec, *end = colon;
    if (*start == '[' && end > start && end[-1] == ']')
      ++start, --end;
    if (end - start <= 0 || end - start >= (long)sizeof host) {
      fprintf(stderr, "--listen: invalid host in %s\n", spec);
      return 0;
    }
    memcpy(host, start, end - start);
    host[end - start] = 0;
    port = colon + 1;
  }
  char *rest;
  long number = strtol(port, &rest, 10);
  if (!*port || *rest || number < 0 || number > 65535) {
    fprintf(stderr, "--listen: invalid port in %s\n", spec);
    return 0;
  }

  struct addrinfo hints, *list = NULL, *it;
  memset(&hints, 0, sizeof hints);
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE | AI_NUMERICSERV;
  int status = getaddrinfo(host, port, &hints, &list);
  if (status) {
    fprintf(stderr, "--listen: %s: %s\n", host, gai_strerror(status));
    return 0;
  }
  int listener = -1;
  for (it = list; it; it = it->ai_next) {
    int one = 1;
    listener = socket(it->ai_family, it->ai_socktype, it->ai_protocol);
    if (listener < 0)
      continue;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (!bind(listener, it->ai_addr, it->ai_addrlen) && !listen(listener, 1))
      break;
    close(listener);
    listener = -1;
  }
  freeaddrinfo(list);
  if (listener < 0) {
    fprintf(stderr, "--listen: cannot listen on %s:%s: %s\n", host, port,
            strerror(errno));
    return 0;
  }

  // Report the bound port, which differs from the request for port 0.
  struct sockaddr_storage bound;
  socklen_t size = sizeof bound;
  unsigned actual = (unsigned)number;
  if (!getsockname(listener, (struct sockaddr *)&bound, &size))
    actual = ntohs(bound.ss_family == AF_INET6
                       ? ((struct sockaddr_in6 *)&bound)->sin6_port
                       : ((struct sockaddr_in *)&bound)->sin_port);
  fprintf(stderr, "bgdi-debug: waiting for a debugger on %s:%u\n", host, actual);

  int client;
  do
    client = accept(listener, NULL, NULL);
  while (client < 0 && errno == EINTR);
  close(listener);
  if (client < 0) {
    fprintf(stderr, "--listen: accept failed: %s\n", strerror(errno));
    return 0;
  }
  int one = 1;
  setsockopt(client, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
  // A closed connection must end the game through EOF, not SIGPIPE.
  signal(SIGPIPE, SIG_IGN);
  fflush(stdout);
  fflush(stderr);
  if (dup2(client, 0) < 0 || dup2(client, 1) < 0 || dup2(client, 2) < 0) {
    fprintf(stderr, "--listen: cannot use the connection: %s\n", strerror(errno));
    return 0;
  }
  if (client > 2)
    close(client);
  return 1;
}
