/* Sockets: `internal.net` (added to programs that import net). TCP and UDP, over IPv4 and IPv6. A
 * handle is the system's socket number. */
#ifdef _WIN32
typedef uintptr_t AvSock;
#define AV_BAD_SOCK (~(uintptr_t)0)
#define AV_AF_INET6 23
struct av_addrinfo { int flags, family, socktype, protocol; size_t addrlen; char* canonname; void* addr; struct av_addrinfo* next; };
struct av_pollfd { AvSock fd; short events, revents; };
static struct {
  int (__stdcall *WSAStartup)(uint16_t, void*);
  int (__stdcall *WSAGetLastError)(void);
  AvSock (__stdcall *socket)(int, int, int);
  int (__stdcall *bind)(AvSock, const void*, int);
  int (__stdcall *listen)(AvSock, int);
  AvSock (__stdcall *accept)(AvSock, void*, int*);
  int (__stdcall *connect)(AvSock, const void*, int);
  int (__stdcall *send)(AvSock, const char*, int, int);
  int (__stdcall *recv)(AvSock, char*, int, int);
  int (__stdcall *sendto)(AvSock, const char*, int, int, const void*, int);
  int (__stdcall *recvfrom)(AvSock, char*, int, int, void*, int*);
  int (__stdcall *WSAPoll)(struct av_pollfd*, unsigned long, int);
  int (__stdcall *closesocket)(AvSock);
  int (__stdcall *getsockname)(AvSock, void*, int*);
  int (__stdcall *getpeername)(AvSock, void*, int*);
  int (__stdcall *setsockopt)(AvSock, int, int, const char*, int);
  int (__stdcall *getsockopt)(AvSock, int, int, char*, int*);
  int (__stdcall *ioctlsocket)(AvSock, long, unsigned long*);
  int (__stdcall *getaddrinfo)(const char*, const char*, const struct av_addrinfo*, struct av_addrinfo**);
  void (__stdcall *freeaddrinfo)(struct av_addrinfo*);
} av_ws;
static volatile int av_ws_ready = 0;
static void av_net_init(void) {
  if (av_ws_ready) return;
  void* h = av_dl_open("ws2_32");
  if (!h) av_panic("could not load ws2_32.dll (the sockets of Windows)");
#define AV_WS(name) *(void**)&av_ws.name = av_dl_find(h, #name)
  AV_WS(WSAStartup); AV_WS(WSAGetLastError); AV_WS(socket); AV_WS(bind); AV_WS(listen); AV_WS(accept); AV_WS(connect);
  AV_WS(send); AV_WS(recv); AV_WS(sendto); AV_WS(recvfrom); AV_WS(WSAPoll); AV_WS(closesocket); AV_WS(getsockname); AV_WS(getpeername);
  AV_WS(getaddrinfo); AV_WS(freeaddrinfo); AV_WS(setsockopt); AV_WS(getsockopt); AV_WS(ioctlsocket);
#undef AV_WS
  static char wsa_data[1024];
  av_ws.WSAStartup(0x0202, wsa_data);
  av_ws_ready = 1;
}
#define av_sk_socket(a, b, c) av_ws.socket(a, b, c)
#define av_sk_bind(s, a, n) av_ws.bind(s, a, n)
#define av_sk_listen(s, n) av_ws.listen(s, n)
#define av_sk_accept(s) av_ws.accept(s, NULL, NULL)
#define av_sk_connect(s, a, n) av_ws.connect(s, a, n)
#define av_sk_send(s, p, n) av_ws.send(s, p, n, 0)
#define av_sk_recv(s, p, n) av_ws.recv(s, p, n, 0)
#define av_sk_sendto(s, p, n, a, an) av_ws.sendto(s, p, n, 0, a, an)
#define av_sk_close(s) av_ws.closesocket(s)
static int av_sk_name(AvSock s, void* a, int n) { return av_ws.getsockname(s, a, &n); }
static int av_sk_peer(AvSock s, void* a, int n) { return av_ws.getpeername(s, a, &n); }
static int av_sk_recvfrom(AvSock s, char* p, int n, void* a, int* an) { return av_ws.recvfrom(s, p, n, 0, a, an); }
/* WSAECONNRESET: Windows reports an earlier datagram that found nobody on the next receive. */
static int av_sk_reset(void) { return av_ws.WSAGetLastError() == 10054; }
/* 1 when a datagram is waiting, 0 when `ms` went by first. */
static int av_sk_wait(AvSock s, int ms) {
  struct av_pollfd p = { s, 0x0100 /* POLLRDNORM */, 0 };
  return av_ws.WSAPoll(&p, 1, ms) > 0;
}
/* 1 when the socket can be written to (`write` = 1) or read from (0), 0 when `ms` went by first. */
static int av_sk_wait_ev(AvSock s, int write, int ms) {
  struct av_pollfd p = { s, (short)(write ? 0x0010 /* POLLWRNORM */ : 0x0100), 0 };
  return av_ws.WSAPoll(&p, 1, ms) > 0;
}
static int av_sk_nonblock(AvSock s, int on) { unsigned long v = (unsigned long)on; return av_ws.ioctlsocket(s, (long)0x8004667E, &v); }
/* After a call that failed: because it would have to wait (or a connect is under way)? */
static int av_sk_blocked(void) { int e = av_ws.WSAGetLastError(); return e == 10035 || e == 10036; }
static int av_sk_so_error(AvSock s) { int e = 0, n = (int)sizeof e; return av_ws.getsockopt(s, 0xFFFF, 0x1007, (char*)&e, &n) != 0 ? -1 : e; }
static int av_sk_setopt(AvSock s, int level, int name, const void* p, int n) { return av_ws.setsockopt(s, level, name, (const char*)p, n); }
#define AV_SOL_SOCKET 0xFFFF
#define AV_SO_BROADCAST 0x20
#define AV_IPPROTO_IP 0
#define AV_IP_ADD 12
#define AV_IP_DROP 13
#define AV_IPPROTO_IPV6 41
#define AV_IP6_ADD 12
#define AV_IP6_DROP 13
#define AV_IP_MIF 9
#define AV_IP_MTTL 10
#define AV_IP_MLOOP 11
#define AV_IP6_MIF 9
#define AV_IP6_MHOPS 10
#define AV_IP6_MLOOP 11
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <poll.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
typedef int AvSock;
#define AV_BAD_SOCK (-1)
#define AV_AF_INET6 AF_INET6
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
static void av_net_init(void) {}
/* No socket goes to a program this one starts. */
#ifdef __linux__
extern int accept4(int, struct sockaddr*, socklen_t*, int); /* (behind _GNU_SOURCE in the C library) */
#define av_sk_socket(a, b, c) socket(a, (b) | SOCK_CLOEXEC, c)
#define av_sk_accept(s) accept4(s, NULL, NULL, SOCK_CLOEXEC)
#else
static AvSock av_sk_own(AvSock s) { if (s >= 0) fcntl(s, F_SETFD, FD_CLOEXEC); return s; }
#define av_sk_socket(a, b, c) av_sk_own(socket(a, b, c))
#define av_sk_accept(s) av_sk_own(accept(s, NULL, NULL))
#endif
#define av_sk_bind(s, a, n) bind(s, (const struct sockaddr*)(a), n)
#define av_sk_listen(s, n) listen(s, n)
#define av_sk_connect(s, a, n) connect(s, (const struct sockaddr*)(a), n)
#define av_sk_send(s, p, n) send(s, p, (size_t)(n), MSG_NOSIGNAL)
#define av_sk_recv(s, p, n) recv(s, p, (size_t)(n), 0)
#define av_sk_sendto(s, p, n, a, an) sendto(s, p, (size_t)(n), 0, (const struct sockaddr*)(a), (socklen_t)(an))
#define av_sk_close(s) close(s)
static int av_sk_name(AvSock s, void* a, int n) { socklen_t len = (socklen_t)n; return getsockname(s, (struct sockaddr*)a, &len); }
static int av_sk_peer(AvSock s, void* a, int n) { socklen_t len = (socklen_t)n; return getpeername(s, (struct sockaddr*)a, &len); }
static int av_sk_recvfrom(AvSock s, char* p, int n, void* a, int* an) {
  socklen_t len = (socklen_t)*an;
  int k = (int)recvfrom(s, p, (size_t)n, 0, (struct sockaddr*)a, &len);
  *an = (int)len;
  return k;
}
static int av_sk_reset(void) { return errno == ECONNREFUSED || errno == EINTR; }
static int av_sk_wait(AvSock s, int ms) {
  struct pollfd p;
  p.fd = s; p.events = POLLIN; p.revents = 0;
  int r;
  do { r = poll(&p, 1, ms); } while (r < 0 && errno == EINTR);
  return r > 0;
}
static int av_sk_wait_ev(AvSock s, int write, int ms) {
  struct pollfd p;
  p.fd = s; p.events = write ? POLLOUT : POLLIN; p.revents = 0;
  int r;
  do { r = poll(&p, 1, ms); } while (r < 0 && errno == EINTR);
  return r > 0;
}
static int av_sk_nonblock(AvSock s, int on) {
  int f = fcntl(s, F_GETFL, 0);
  return f < 0 ? -1 : fcntl(s, F_SETFL, on ? (f | O_NONBLOCK) : (f & ~O_NONBLOCK));
}
static int av_sk_blocked(void) { return errno == EWOULDBLOCK || errno == EAGAIN || errno == EINPROGRESS || errno == EINTR; }
static int av_sk_so_error(AvSock s) { int e = 0; socklen_t n = sizeof e; return getsockopt(s, SOL_SOCKET, SO_ERROR, &e, &n) != 0 ? -1 : e; }
static int av_sk_setopt(AvSock s, int level, int name, const void* p, int n) { return setsockopt(s, level, name, p, (socklen_t)n); }
#define AV_SOL_SOCKET SOL_SOCKET
#define AV_SO_BROADCAST SO_BROADCAST
#define AV_IPPROTO_IP IPPROTO_IP
#define AV_IP_ADD IP_ADD_MEMBERSHIP
#define AV_IP_DROP IP_DROP_MEMBERSHIP
#define AV_IPPROTO_IPV6 IPPROTO_IPV6
#ifndef IPV6_JOIN_GROUP
#define IPV6_JOIN_GROUP IPV6_ADD_MEMBERSHIP
#endif
#ifndef IPV6_LEAVE_GROUP
#define IPV6_LEAVE_GROUP IPV6_DROP_MEMBERSHIP
#endif
#define AV_IP6_ADD IPV6_JOIN_GROUP
#define AV_IP6_DROP IPV6_LEAVE_GROUP
#define AV_IP_MIF IP_MULTICAST_IF
#define AV_IP_MTTL IP_MULTICAST_TTL
#define AV_IP_MLOOP IP_MULTICAST_LOOP
#define AV_IP6_MIF IPV6_MULTICAST_IF
#define AV_IP6_MHOPS IPV6_MULTICAST_HOPS
#define AV_IP6_MLOOP IPV6_MULTICAST_LOOP
#endif

/* A socket address: `struct sockaddr_in` (16 bytes) or `struct sockaddr_in6` (28), kept as bytes. */
typedef struct { uint8_t b[128]; } AvSockAddr;
static int av_sa_family(const AvSockAddr* a) {
#ifdef __APPLE__
  return a->b[1];
#else
  uint16_t f;
  memcpy(&f, a->b, 2);
  return f;
#endif
}
static void av_sa_set_family(AvSockAddr* a, int family) {
#ifdef __APPLE__
  a->b[0] = family == 2 ? 16 : 28;
  a->b[1] = (uint8_t)family;
#else
  uint16_t f = (uint16_t)family;
  memcpy(a->b, &f, 2);
#endif
}
static int av_sa_len(const AvSockAddr* a) { return av_sa_family(a) == AV_AF_INET6 ? 28 : 16; }

static AV_TLS char av_net_msg[700];
static void av_net_fail(const char* what, AvStr host, int64_t port) {
  if (host.len > 400) host.len = 400;
  if (port < 0) snprintf(av_net_msg, sizeof av_net_msg, "%s", what);
  else if (memchr(host.p, ':', (size_t)host.len) && !(host.len > 0 && host.p[0] == '['))
    snprintf(av_net_msg, sizeof av_net_msg, "%s `[%.*s]:%lld`", what, (int)host.len, host.p, (long long)port);
  else snprintf(av_net_msg, sizeof av_net_msg, "%s `%.*s:%lld`", what, (int)host.len, host.p, (long long)port);
  av_panic(av_net_msg);
}
/* After a failed accept: 1 nobody is waiting (any more), or the one that was is gone already, 2 the system
 * has no memory for another connection, 0 another error. */
static int av_sk_accept_why(void) {
#ifdef _WIN32
  int e = av_ws.WSAGetLastError();
  if (e == 10035 || e == 10054 || e == 10053 || e == 10004) return 1; /* WOULDBLOCK CONNRESET CONNABORTED INTR */
  return e == 10055 ? 2 : 0; /* NOBUFS */
#else
  switch (errno) {
    case EAGAIN: case EINTR: case ECONNABORTED: case EPROTO:
    case ENETDOWN: case EHOSTDOWN: case EHOSTUNREACH: case ENETUNREACH: case ETIMEDOUT:
#ifdef ENONET
    case ENONET:
#endif
      return 1;
    case ENOBUFS: case ENOMEM: return 2;
    default: return 0;
  }
#endif
}
/* Whether the last socket call failed because the process (or the system) has no file descriptor left: EMFILE
 * / ENFILE; Windows WSAEMFILE. */
static int av_sk_full(void) {
#ifdef _WIN32
  return av_ws.WSAGetLastError() == 10024;
#else
  return errno == EMFILE || errno == ENFILE;
#endif
}
/* `av_net_fail`, with ": too many open files" after the address when `full`. */
static void av_net_fail_fd(const char* what, AvStr host, int64_t port, int full) {
  if (!full) av_net_fail(what, host, port);
  if (host.len > 400) host.len = 400;
  if (memchr(host.p, ':', (size_t)host.len) && !(host.len > 0 && host.p[0] == '['))
    snprintf(av_net_msg, sizeof av_net_msg, "%s `[%.*s]:%lld`: too many open files", what, (int)host.len, host.p, (long long)port);
  else snprintf(av_net_msg, sizeof av_net_msg, "%s `%.*s:%lld`: too many open files", what, (int)host.len, host.p, (long long)port);
  av_panic(av_net_msg);
}

/* The address of `host` ("" is every IPv4 address of this computer; "::1" or "[::1]" is IPv6) and `port`. A
 * name gives its IPv4 address when it has one, else its IPv6 one. */
#define AV_NET_MAX_ADDRS 16
/* Up to `max` addresses (at least one, else it fails): IPv4 ones first, then IPv6 ones, each in the order the
 * system gives them; `connect` tries them in turn. */
static int av_net_addrs(AvStr host, int64_t port, AvSockAddr* out, int max, const char* what) {
  int n = 0;
  memset(out, 0, sizeof *out);
  if (port < 0 || port > 65535) av_net_fail("the port must be from 0 to 65535, not", AV_S(""), port);
  /* A byte no name or address has: the system would read a name up to a 0 byte */
  for (int64_t i = 0; i < host.len; i++)
    if ((uint8_t)host.p[i] <= 32 || host.p[i] == 127) av_panic("net: a host name or address must not have spaces or control characters");
  AvStr h = host;
  if (h.len >= 2 && h.p[0] == '[' && h.p[h.len - 1] == ']') { h.p++; h.len -= 2; }
  if (h.len == 0) {
    av_sa_set_family(&out[0], 2); /* AF_INET */
    n = 1;
  } else {
    char name[300];
    if (h.len >= (int64_t)sizeof name) av_net_fail(what, host, port);
    memcpy(name, h.p, (size_t)h.len); name[h.len] = 0;
#ifdef _WIN32
    struct av_addrinfo hints = { 0 }, *found = NULL, *f;
    if (av_ws.getaddrinfo(name, NULL, &hints, &found) != 0 || !found) av_net_fail(what, host, port);
    for (int pass = 0; pass < 2; pass++)
      for (f = found; f; f = f->next)
        if (n < max && f->family == (pass ? AV_AF_INET6 : 2) && f->addrlen <= sizeof out->b) { memset(&out[n], 0, sizeof out[n]); memcpy(out[n].b, f->addr, f->addrlen); n++; }
    av_ws.freeaddrinfo(found);
#else
    struct addrinfo hints, *found = NULL, *f;
    memset(&hints, 0, sizeof hints);
    if (getaddrinfo(name, NULL, &hints, &found) != 0 || !found) av_net_fail(what, host, port);
    for (int pass = 0; pass < 2; pass++)
      for (f = found; f; f = f->ai_next)
        if (n < max && f->ai_family == (pass ? AF_INET6 : AF_INET) && f->ai_addrlen <= sizeof out->b) { memset(&out[n], 0, sizeof out[n]); memcpy(out[n].b, f->ai_addr, f->ai_addrlen); n++; }
    freeaddrinfo(found);
#endif
    if (n == 0) av_net_fail(what, host, port);
  }
  for (int i = 0; i < n; i++) { out[i].b[2] = (uint8_t)(port >> 8); out[i].b[3] = (uint8_t)port; }
  return n;
}
/* The first of them. */
static void av_net_addr(AvStr host, int64_t port, AvSockAddr* a, const char* what) {
  AvSockAddr all[AV_NET_MAX_ADDRS];
  av_net_addrs(host, port, all, AV_NET_MAX_ADDRS, what);
  *a = all[0];
}

/* An address as text: IPv4 as four numbers, IPv6 in the short form of RFC 5952, as the interpreter writes it. */
static AvStr av_net_ip_text(const AvSockAddr* a) {
  char t[64];
  int n = 0;
  if (av_sa_family(a) != AV_AF_INET6) {
    n = snprintf(t, sizeof t, "%d.%d.%d.%d", a->b[4], a->b[5], a->b[6], a->b[7]);
    return av_copy(t, n);
  }
  unsigned g[8];
  for (int i = 0; i < 8; i++) g[i] = ((unsigned)a->b[8 + 2 * i] << 8) | a->b[9 + 2 * i];
  int best = 8, best_len = 0;
  for (int i = 0; i < 8;) {
    if (g[i] == 0) {
      int start = i;
      while (i < 8 && g[i] == 0) i++;
      if (i - start > best_len && i - start >= 2) { best = start; best_len = i - start; }
    } else i++;
  }
  for (int i = 0; i < 8;) {
    if (i == best) { t[n++] = ':'; t[n++] = ':'; i += best_len; continue; }
    if (n > 0 && t[n - 1] != ':') t[n++] = ':';
    n += snprintf(t + n, sizeof t - (size_t)n, "%x", g[i]);
    i++;
  }
  return av_copy(t, n);
}

static int64_t av_net_listen(AvStr host, int64_t port) {
  av_net_init();
  AvSockAddr a;
  av_net_addr(host, port, &a, "net.listen: could not listen on");
  AvSock s = av_sk_socket(av_sa_family(&a), 1, 0);
  if (s == AV_BAD_SOCK) av_net_fail_fd("net.listen: could not listen on", host, port, av_sk_full());
#ifndef _WIN32
  int one = 1;
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
#endif
  if (av_sk_bind(s, &a, av_sa_len(&a)) != 0 || av_sk_listen(s, 128) != 0) {
    av_sk_close(s);
    av_net_fail("net.listen: could not listen on", host, port);
  }
  av_sk_nonblock(s, 1); /* (see av_net_accept_for) */
  return (int64_t)s;
}
static int64_t av_net_port(int64_t h) {
  av_net_init();
  AvSockAddr a;
  memset(&a, 0, sizeof a);
  if (av_sk_name((AvSock)h, &a, (int)sizeof a) != 0) av_net_fail("net.localPort: not an open socket", AV_S(""), -1);
  if (av_sa_family(&a) == 1) return 0; /* a Unix domain socket has no port */
  return ((int64_t)a.b[2] << 8) | a.b[3];
}
static AvStr av_net_peer_address(int64_t h) {
  av_net_init();
  AvSockAddr a;
  memset(&a, 0, sizeof a);
  if (av_sk_peer((AvSock)h, &a, (int)sizeof a) != 0) av_net_fail("net.peerAddress: not a connection that is open", AV_S(""), -1);
  if (av_sa_family(&a) == 1) return AV_S(""); /* a Unix domain socket */
  return av_net_ip_text(&a);
}
/* The next connection of the listener: `ms` < 0 waits as long as it takes, else AV_BAD_SOCK when none came in
 * time. */
static AvSock av_net_accept_for(int64_t h, int64_t ms, const char* what) {
  av_net_init();
  av_flush();
  int64_t end = ms < 0 ? 0 : av_now() + ms;
  for (;;) {
    AvSock c = av_sk_accept((AvSock)h);
    if (c != AV_BAD_SOCK) {
#ifndef __linux__
      av_sk_nonblock(c, 0); /* (Windows, macOS: as the listener) */
#endif
      return c;
    }
    int why = av_sk_accept_why();
    if (why != 1) {
      snprintf(av_net_msg, sizeof av_net_msg, "%s: %s", what,
               why == 2 ? "the system has no memory for another connection" : av_sk_full() ? "too many open files" : "not an open listener");
      av_panic(av_net_msg);
    }
    int64_t left = ms < 0 ? 3600000 : end - av_now();
    if (left < 0) left = 0;
    if (left > 0x7FFFFFFF) left = 0x7FFFFFFF;
    if (!av_sk_wait((AvSock)h, (int)left) && ms >= 0) return AV_BAD_SOCK;
  }
}
static int64_t av_net_accept(int64_t h) { return (int64_t)av_net_accept_for(h, -1, "net.accept"); }
/* `net.acceptWithin`: as `av_net_accept`, but NULL when no connection came within `ms` milliseconds. */
static int64_t* av_net_accept_within(int64_t h, int64_t ms) {
  AvSock c = av_net_accept_for(h, ms < 0 ? 0 : ms, "net.acceptWithin");
  if (c == AV_BAD_SOCK) return NULL;
  int64_t* r = av_alloc(sizeof(int64_t));
  *r = (int64_t)c;
  return r;
}
/* Connects to the addresses of `host` in turn: the first that connects. `ms` < 0: no time limit; else
 * `*timed_out` is set (and -1 given) when `ms` milliseconds in all went by first. */
static int64_t av_net_connect_any(AvStr host, int64_t port, int64_t ms, int* timed_out) {
  av_net_init();
  av_flush();
  AvSockAddr all[AV_NET_MAX_ADDRS];
  int n = av_net_addrs(host, port, all, AV_NET_MAX_ADDRS, "net.connect: could not connect to");
  int64_t end = ms < 0 ? 0 : av_now() + ms;
  *timed_out = 0;
  for (int i = 0; i < n; i++) {
    AvSock s = av_sk_socket(av_sa_family(&all[i]), 1, 0);
    if (s == AV_BAD_SOCK) {
      if (av_sk_full()) { *timed_out = 2; return -1; }
      continue;
    }
    if (ms < 0) {
      if (av_sk_connect(s, &all[i], av_sa_len(&all[i])) == 0) return (int64_t)s;
      av_sk_close(s);
      continue;
    }
    av_sk_nonblock(s, 1);
    int ok = av_sk_connect(s, &all[i], av_sa_len(&all[i])) == 0;
    if (!ok && av_sk_blocked()) {
      int64_t left = end - av_now();
      if (left < 0) left = 0;
      if (!av_sk_wait_ev(s, 1, left > 0x7FFFFFFF ? 0x7FFFFFFF : (int)left)) { av_sk_close(s); *timed_out = 1; return -1; }
      ok = av_sk_so_error(s) == 0;
    }
    if (ok) { av_sk_nonblock(s, 0); return (int64_t)s; }
    av_sk_close(s);
  }
  return -1;
}
static int64_t av_net_connect(AvStr host, int64_t port) {
  int t;
  int64_t s = av_net_connect_any(host, port, -1, &t);
  if (s < 0) av_net_fail_fd("net.connect: could not connect to", host, port, t == 2);
  return s;
}
/* `net.connectWithin`: NULL when no connection was made within `ms` milliseconds. */
static int64_t* av_net_connect_within(AvStr host, int64_t port, int64_t ms) {
  int t;
  int64_t s = av_net_connect_any(host, port, ms < 0 ? 0 : ms, &t);
  if (s < 0 && t == 1) return NULL;
  if (s < 0) av_net_fail_fd("net.connect: could not connect to", host, port, t == 2);
  int64_t* r = av_alloc(sizeof(int64_t));
  *r = s;
  return r;
}

/* Unix domain sockets (`net.connectUnix`, `net.listenUnix`): AF_UNIX is 1 everywhere. */
static void av_net_unix_fail(const char* what, AvStr path, int full) {
  if (path.len > 400) path.len = 400;
  snprintf(av_net_msg, sizeof av_net_msg, "%s `%.*s`%s", what, (int)path.len, path.p, full ? ": too many open files" : "");
  av_panic(av_net_msg);
}
/* `struct sockaddr_un` for `path` into `a`; the result is its length. */
static int av_net_unix_addr(AvStr path, AvSockAddr* a, const char* what) {
#ifdef __APPLE__
  const int64_t room = 104;
#else
  const int64_t room = 108;
#endif
  int abstract_name = 0;
#ifdef __linux__
  abstract_name = path.len > 0 && path.p[0] == '@';
#endif
  if (path.len == 0 || path.len >= room || memchr(path.p, 0, (size_t)path.len)) av_net_unix_fail(what, path, 0);
  memset(a, 0, sizeof *a);
#ifdef __APPLE__
  a->b[0] = (uint8_t)(2 + path.len + 1);
  a->b[1] = 1;
#else
  uint16_t f = 1;
  memcpy(a->b, &f, 2);
#endif
  memcpy(a->b + 2, path.p, (size_t)path.len);
  if (abstract_name) { a->b[2] = 0; return 2 + (int)path.len; }
  return 2 + (int)path.len + 1;
}
static int64_t av_net_connect_unix(AvStr path) {
  const char* what = "net.connectUnix: could not connect to";
  av_net_init();
  av_flush();
  AvSockAddr a;
  int n = av_net_unix_addr(path, &a, what);
  AvSock s = av_sk_socket(1, 1, 0);
  if (s == AV_BAD_SOCK) av_net_unix_fail(what, path, av_sk_full());
  if (av_sk_connect(s, &a, n) != 0) { av_sk_close(s); av_net_unix_fail(what, path, 0); }
  return (int64_t)s;
}
static int64_t av_net_listen_unix(AvStr path) {
  const char* what = "net.listenUnix: could not listen on";
  av_net_init();
  AvSockAddr a;
  int n = av_net_unix_addr(path, &a, what);
  AvSock s = av_sk_socket(1, 1, 0);
  if (s == AV_BAD_SOCK) av_net_unix_fail(what, path, av_sk_full());
  if (av_sk_bind(s, &a, n) != 0 || av_sk_listen(s, 128) != 0) { av_sk_close(s); av_net_unix_fail(what, path, 0); }
  av_sk_nonblock(s, 1); /* (see av_net_accept_for) */
  return (int64_t)s;
}
/* A send or receive that failed only because another task is in `writeWithin` on this socket, which makes it
 * one that does not wait: waits for it and says to go on. */
static int av_net_again(int64_t h, int write) {
  if (!av_sk_blocked()) return 0;
  av_sk_wait_ev((AvSock)h, write, 1000);
  return 1;
}
static void av_net_send(int64_t h, const char* p, int64_t n) {
  av_net_init();
  while (n > 0) {
    int k = (int)av_sk_send((AvSock)h, p, n > (1 << 30) ? (1 << 30) : (int)n);
    if (k < 0 && av_net_again(h, 1)) continue;
    if (k <= 0) av_net_fail("net.write: the connection is closed", AV_S(""), -1);
    p += k; n -= k;
  }
}
static void av_net_write(int64_t h, AvStr s) { av_net_send(h, s.p, s.len); }
static void av_net_write_bytes(int64_t h, AvArr* a) { av_net_send(h, a->data, a->len); }
/* `net.writeWithin`: the number of bytes handed to the system within `ms` milliseconds in all. */
static int64_t av_net_write_within(int64_t h, AvArr* a, int64_t ms) {
  av_net_init();
  av_flush();
  int64_t end = av_now() + (ms < 0 ? 0 : ms), off = 0;
  av_sk_nonblock((AvSock)h, 1);
  while (off < a->len) {
    int64_t part = a->len - off;
    int k = (int)av_sk_send((AvSock)h, a->data + off, part > (1 << 30) ? (1 << 30) : (int)part);
    if (k > 0) { off += k; continue; }
    if (k < 0 && av_sk_blocked()) {
      int64_t left = end - av_now();
      if (left <= 0 || !av_sk_wait_ev((AvSock)h, 1, left > 0x7FFFFFFF ? 0x7FFFFFFF : (int)left)) break;
      continue;
    }
    av_sk_nonblock((AvSock)h, 0);
    av_net_fail("net.writeWithin: the connection is closed", AV_S(""), -1);
  }
  av_sk_nonblock((AvSock)h, 0);
  return off;
}
/* Up to `max` bytes, waiting for at least one; 0 at the end of the connection. */
static int64_t av_net_recv(int64_t h, char* buf, int64_t max) {
  av_net_init();
  av_flush();
  int k;
  do k = (int)av_sk_recv((AvSock)h, buf, max > (1 << 30) ? (1 << 30) : (int)max);
  while (k < 0 && av_net_again(h, 0));
  if (k < 0) av_net_fail("net.read: the connection failed", AV_S(""), -1);
  return k;
}
static char* av_net_buf(int64_t max) {
  if (max <= 0) av_panic("net.read: the most bytes to read must be at least 1");
  return av_raw_alloc(max);
}
static AvStr av_net_read(int64_t h, int64_t max) {
  char* b = av_net_buf(max);
  int64_t k = av_net_recv(h, b, max);
  AvStr s = av_copy(b, k);
  free(b);
  return s;
}
static AvArr* av_net_read_bytes(int64_t h, int64_t max) {
  char* b = av_net_buf(max);
  int64_t k = av_net_recv(h, b, max);
  AvArr* a = av_bytes(b, k);
  free(b);
  return a;
}
/* `net.readWithin`: as `av_net_read_bytes`, but NULL when nothing came within `ms` milliseconds. */
static AvArr* av_net_read_within(int64_t h, int64_t max, int64_t ms) {
  av_net_init();
  if (max <= 0) av_panic("net.readWithin: the most bytes to read must be at least 1");
  av_flush();
  if (!av_sk_wait((AvSock)h, ms < 0 ? 0 : ms > 0x7FFFFFFF ? 0x7FFFFFFF : (int)ms)) return NULL;
  char* b = av_raw_alloc(max);
  int k = (int)av_sk_recv((AvSock)h, b, max > (1 << 30) ? (1 << 30) : (int)max);
  if (k < 0) { free(b); av_net_fail("net.readWithin: the connection failed", AV_S(""), -1); }
  AvArr* a = av_bytes(b, k);
  free(b);
  return a;
}
/* `net.waitAny`: the sockets of `socks` (in order) that a read / accept / receive would not wait for, after
 * at most `ms` milliseconds. */
#ifdef _WIN32
#define AV_PFD struct av_pollfd
#define AV_POLL_IN 0x0100
#define AV_POLL_READY (0x0100 | 0x0200 | 0x0002 | 0x0001)
#define AV_POLL_NVAL 0x0004
#define av_poll_call(p, n, ms) av_ws.WSAPoll((p), (unsigned long)(n), (ms))
#define av_poll_intr() 0
#else
#define AV_PFD struct pollfd
#define AV_POLL_IN POLLIN
#define AV_POLL_READY (POLLIN | POLLHUP | POLLERR)
#define AV_POLL_NVAL POLLNVAL
#define av_poll_call(p, n, ms) poll((p), (nfds_t)(n), (ms))
#define av_poll_intr() (errno == EINTR)
#endif
static AvArr* av_net_wait_any(AvArr* socks, int64_t ms) {
  av_net_init();
  av_flush();
  int64_t n = socks->len, end = av_now() + (ms < 0 ? 0 : ms);
  AvArr* out = av_arr_lit(sizeof(int64_t), 0, NULL);
  if (n == 0) { av_sleep(ms < 0 ? 0 : ms); return out; }
  AV_PFD* p = (AV_PFD*)av_raw_alloc(n * (int64_t)sizeof(AV_PFD));
  for (;;) {
    for (int64_t i = 0; i < n; i++) {
      p[i].fd = (AvSock)((int64_t*)socks->data)[i];
      p[i].events = AV_POLL_IN;
      p[i].revents = 0;
    }
    int64_t left = end - av_now();
    if (left < 0) left = 0;
    int r = av_poll_call(p, n, left > 0x7FFFFFFF ? 0x7FFFFFFF : (int)left);
    if (r < 0 && av_poll_intr()) continue;
    if (r < 0) { free(p); av_panic("net.waitAny: the system could not wait for these sockets"); }
    for (int64_t i = 0; i < n; i++)
      if (p[i].revents & AV_POLL_NVAL) { free(p); av_panic("net.waitAny: not an open socket"); }
    for (int64_t i = 0; i < n; i++)
      if (p[i].revents & AV_POLL_READY) { int64_t s = ((int64_t*)socks->data)[i]; av_arr_push(out, &s); }
    break;
  }
  free(p);
  return out;
}
/* One line without its "\n" (or "\r\n"); NULL at the end of the connection. */
/* Reads a line of at most `max` bytes, without its line break. */
static AvStr* av_net_read_line(int64_t h, int64_t max) {
  if (max <= 0) av_panic("net.readLine: the longest line must be at least 1 byte");
  int64_t n = 0, cap = 128;
  char* b = av_raw_alloc(cap);
  char c;
  int got = 0;
  while (av_net_recv(h, &c, 1) == 1) {
    got = 1;
    if (c == '\n') break;
    if (n > max || (n == max && c != '\r')) {
      free(b);
      char m[96]; snprintf(m, sizeof m, "net.readLine: the line is longer than %lld bytes", (long long)max);
      av_panic(m);
    }
    if (n == cap) { cap *= 2; b = realloc(b, (size_t)cap); if (!b) av_panic("out of memory"); }
    b[n++] = c;
  }
  if (!got) { free(b); return NULL; }
  if (n > 0 && b[n - 1] == '\r') n--;
  AvStr* r = av_alloc(sizeof(AvStr));
  *r = av_copy(b, n);
  free(b);
  return r;
}

typedef struct { int64_t sock; AvSockAddr from; } AvUdpFrom;
static AvUdpFrom* av_udp_from = NULL;
static int64_t av_udp_n = 0, av_udp_cap = 0;
#ifdef AV_TASKS
static AvMutex av_udp_mutex = AV_MUTEX_INIT;
#define AV_UDP_LOCK() av_mutex_lock(&av_udp_mutex)
#define AV_UDP_UNLOCK() av_mutex_unlock(&av_udp_mutex)
#else
#define AV_UDP_LOCK() ((void)0)
#define AV_UDP_UNLOCK() ((void)0)
#endif
static void av_udp_note(int64_t s, const AvSockAddr* from) {
  AV_UDP_LOCK();
  int64_t i = 0;
  while (i < av_udp_n && av_udp_from[i].sock != s) i++;
  if (i == av_udp_n) {
    if (av_udp_n == av_udp_cap) {
      av_udp_cap = av_udp_cap ? av_udp_cap * 2 : 8;
      av_udp_from = realloc(av_udp_from, (size_t)av_udp_cap * sizeof *av_udp_from);
      if (!av_udp_from) av_panic("out of memory");
    }
    av_udp_n++;
  }
  av_udp_from[i].sock = s;
  av_udp_from[i].from = *from;
  AV_UDP_UNLOCK();
}
static void av_udp_forget(int64_t s) {
  AV_UDP_LOCK();
  for (int64_t i = 0; i < av_udp_n; i++) if (av_udp_from[i].sock == s) { av_udp_from[i] = av_udp_from[--av_udp_n]; break; }
  AV_UDP_UNLOCK();
}
static int av_udp_last(int64_t s, AvSockAddr* out) {
  int found = 0;
  AV_UDP_LOCK();
  for (int64_t i = 0; i < av_udp_n; i++) if (av_udp_from[i].sock == s) { *out = av_udp_from[i].from; found = 1; break; }
  AV_UDP_UNLOCK();
  return found;
}

static int64_t av_net_udp_bind(AvStr host, int64_t port) {
  av_net_init();
  const char* what = "net.udpBind: could not bind";
  AvSockAddr a;
  av_net_addr(host, port, &a, what);
  AvSock s = av_sk_socket(av_sa_family(&a), 2, 0); /* SOCK_DGRAM */
  if (s == AV_BAD_SOCK) av_net_fail_fd(what, host, port, av_sk_full());
  if (av_sk_bind(s, &a, av_sa_len(&a)) != 0) {
    av_sk_close(s);
    av_net_fail(what, host, port);
  }
  return (int64_t)s;
}
static void av_net_send_to(int64_t h, AvStr host, int64_t port, AvArr* data) {
  av_net_init();
  const char* what = "net.sendTo: could not send to";
  AvSockAddr a;
  av_net_addr(host, port, &a, what);
  if (data->len > 65535 || av_sk_sendto((AvSock)h, data->data, (int)data->len, &a, av_sa_len(&a)) != (int)data->len) av_net_fail(what, host, port);
}
/* The next datagram, cut to `max` bytes; NULL when `ms` >= 0 and none came in that time. */
static AvArr* av_net_receive(int64_t h, int64_t max, int64_t ms, const char* op) {
  av_net_init();
  if (max <= 0) {
    snprintf(av_net_msg, sizeof av_net_msg, "net.%s: the most bytes to read must be at least 1", op);
    av_panic(av_net_msg);
  }
  av_flush();
  /* A whole datagram is read, then cut to `max`: the rest of a longer one is lost */
  char* b = av_raw_alloc(65536);
  AvSockAddr from;
  int k;
  for (;;) {
    if (ms >= 0 && !av_sk_wait((AvSock)h, ms > 0x7FFFFFFF ? 0x7FFFFFFF : (int)ms)) { free(b); return NULL; }
    memset(&from, 0, sizeof from);
    int flen = (int)sizeof from.b;
    k = av_sk_recvfrom((AvSock)h, b, 65536, &from, &flen);
    if (k >= 0) break;
    if (!av_sk_reset()) {
      free(b);
      snprintf(av_net_msg, sizeof av_net_msg, "net.%s: not an open UDP socket", op);
      av_panic(av_net_msg);
    }
  }
  av_udp_note(h, &from);
  AvArr* r = av_bytes(b, k < max ? k : max);
  free(b);
  return r;
}
static AvArr* av_net_receive_from(int64_t h, int64_t max) { return av_net_receive(h, max, -1, "receiveFrom"); }
static AvArr* av_net_receive_within(int64_t h, int64_t max, int64_t ms) { return av_net_receive(h, max, ms < 0 ? 0 : ms, "receiveWithin"); }
static AvStr av_net_sender(int64_t h) {
  AvSockAddr a;
  if (!av_udp_last(h, &a)) av_panic("net.sender: no datagram has arrived on this socket");
  return av_net_ip_text(&a);
}
static int64_t av_net_sender_port(int64_t h) {
  AvSockAddr a;
  if (!av_udp_last(h, &a)) av_panic("net.senderPort: no datagram has arrived on this socket");
  return ((int64_t)a.b[2] << 8) | a.b[3];
}

/* `net.setBroadcast`, `net.joinGroup`, `net.leaveGroup`. */
static void av_net_set_broadcast(int64_t h, bool on) {
  av_net_init();
  int v = on ? 1 : 0;
  if (av_sk_setopt((AvSock)h, AV_SOL_SOCKET, AV_SO_BROADCAST, &v, (int)sizeof v) != 0) av_panic("net.setBroadcast: not an open UDP socket");
}
/* A multicast interface as text into 4 bytes: an IPv4 one by its address (network order), an IPv6 one by its
 * number (the computer's order); "" is the default (0). 0 when the text is not one of that kind. */
static int av_net_iface(AvStr s, int v6, unsigned char o[4]) {
  memset(o, 0, 4);
  if (s.len == 0) return 1;
  unsigned v = 0;
  if (v6) {
    if (s.len > 9) return 0;
    for (int64_t i = 0; i < s.len; i++) {
      if (s.p[i] < '0' || s.p[i] > '9') return 0;
      v = v * 10 + (unsigned)(s.p[i] - '0');
    }
    memcpy(o, &v, 4);
    return 1;
  }
  int part = 0, digits = 0;
  for (int64_t i = 0; i <= s.len; i++) {
    char c = i < s.len ? s.p[i] : '.';
    if (c == '.') {
      if (!digits || part > 3) return 0;
      o[part++] = (unsigned char)v;
      v = 0;
      digits = 0;
    } else if (c >= '0' && c <= '9') {
      v = v * 10 + (unsigned)(c - '0');
      if (++digits > 3 || v > 255) return 0;
    } else {
      return 0;
    }
  }
  return part == 4;
}
static void av_net_group(int64_t h, AvStr group, AvStr iface, const char* op) {
  av_net_init();
  int join = op[0] == 'j';
  snprintf(av_net_msg, sizeof av_net_msg, "net.%s: could not %s", op, join ? "join" : "leave");
  char what[96];
  snprintf(what, sizeof what, "%s", av_net_msg);
  AvSockAddr a;
  av_net_addr(group, 0, &a, what);
  unsigned char m[20];
  memset(m, 0, sizeof m);
  int r = -1;
  if (av_sa_family(&a) == AV_AF_INET6) {
    memcpy(m, a.b + 8, 16); /* ipv6_mreq: the group, then the interface (0: the default) */
    if (av_net_iface(iface, 1, m + 16)) r = av_sk_setopt((AvSock)h, AV_IPPROTO_IPV6, join ? AV_IP6_ADD : AV_IP6_DROP, m, 20);
  } else {
    memcpy(m, a.b + 4, 4); /* ip_mreq: the group, then the interface address (0: the default) */
    if (av_net_iface(iface, 0, m + 4)) r = av_sk_setopt((AvSock)h, AV_IPPROTO_IP, join ? AV_IP_ADD : AV_IP_DROP, m, 8);
  }
  if (r != 0) {
    if (group.len > 400) group.len = 400;
    if (iface.len > 100) iface.len = 100;
    if (iface.len > 0) snprintf(av_net_msg, sizeof av_net_msg, "%s `%.*s` on `%.*s`", what, (int)group.len, group.p, (int)iface.len, iface.p);
    else snprintf(av_net_msg, sizeof av_net_msg, "%s `%.*s`", what, (int)group.len, group.p);
    av_panic(av_net_msg);
  }
}
static void av_net_join_group(int64_t h, AvStr group) { av_net_group(h, group, (AvStr){ "", 0 }, "joinGroup"); }
static void av_net_leave_group(int64_t h, AvStr group) { av_net_group(h, group, (AvStr){ "", 0 }, "leaveGroup"); }
static void av_net_join_group_on(int64_t h, AvStr group, AvStr iface) { av_net_group(h, group, iface, "joinGroupOn"); }
static void av_net_leave_group_on(int64_t h, AvStr group, AvStr iface) { av_net_group(h, group, iface, "leaveGroupOn"); }
/* One multicast option as a whole number: a socket has one family, so one of the two forms refuses; only both
 * is an error. */
static void av_net_mc_option(int64_t h, int v4name, int v6name, int v, const char* what) {
  av_net_init();
  int ok = 0;
#ifdef __APPLE__
  unsigned char c = (unsigned char)v; /* (macOS wants one byte for the IPv4 options) */
  ok |= av_sk_setopt((AvSock)h, AV_IPPROTO_IP, v4name, &c, 1) == 0;
#else
  ok |= av_sk_setopt((AvSock)h, AV_IPPROTO_IP, v4name, &v, (int)sizeof v) == 0;
#endif
  ok |= av_sk_setopt((AvSock)h, AV_IPPROTO_IPV6, v6name, &v, (int)sizeof v) == 0;
  if (!ok) {
    snprintf(av_net_msg, sizeof av_net_msg, "net.%s: not an open UDP socket", what);
    av_panic(av_net_msg);
  }
}
static void av_net_set_multicast_ttl(int64_t h, int64_t hops) {
  if (hops < 0 || hops > 255) av_panic("net.setMulticastTtl: `hops` is 0 to 255");
  av_net_mc_option(h, AV_IP_MTTL, AV_IP6_MHOPS, (int)hops, "setMulticastTtl");
}
static void av_net_set_multicast_loop(int64_t h, bool on) { av_net_mc_option(h, AV_IP_MLOOP, AV_IP6_MLOOP, on ? 1 : 0, "setMulticastLoop"); }
static void av_net_set_multicast_interface(int64_t h, AvStr iface) {
  av_net_init();
  int v6 = 1;
  for (int64_t i = 0; i < iface.len; i++) if (iface.p[i] == '.') v6 = 0; /* dots: an IPv4 interface, digits: an IPv6 one */
  unsigned char o[4];
  int ok = av_net_iface(iface, v6, o) && av_sk_setopt((AvSock)h, v6 ? AV_IPPROTO_IPV6 : AV_IPPROTO_IP, v6 ? AV_IP6_MIF : AV_IP_MIF, o, 4) == 0;
  if (!ok) {
    if (iface.len > 400) iface.len = 400;
    snprintf(av_net_msg, sizeof av_net_msg, "net.setMulticastInterface: could not use `%.*s`", (int)iface.len, iface.p);
    av_panic(av_net_msg);
  }
}

static void av_net_close(int64_t h) { av_net_init(); av_udp_forget(h); av_sk_close((AvSock)h); }
