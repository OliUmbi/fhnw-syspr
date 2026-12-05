# Lesson 9 — Sockets

**Goal:** communicate between processes on the same host (UNIX domain) or over
a network (Internet domain), using stream (TCP) or datagram (UDP) sockets.

---

## 1. Socket basics

A socket is an IPC endpoint identified by a **domain** and a **type**:

```c
int socket(int domain, int type, int protocol);   // fd or -1
```

| domain | address | scope |
|--------|---------|-------|
| `AF_UNIX` / `AF_LOCAL` | file-system path (`sockaddr_un`) | same host |
| `AF_INET` | IPv4 address + port (`sockaddr_in`) | network |
| `AF_INET6` | IPv6 address + port (`sockaddr_in6`) | network |

| type | semantics | protocol |
|------|-----------|----------|
| `SOCK_STREAM` | reliable, bidirectional, connection-oriented **byte stream** | TCP |
| `SOCK_DGRAM` | message-based, connectionless, unreliable (Internet) | UDP |

`protocol` is `0` for these types.

Stream sockets behave like two pipes: `read`/`write` (or `send`/`recv`), no
message boundaries, EOF when the peer closes, `SIGPIPE`/`EPIPE` on write after close.

Datagram sockets preserve message boundaries but not reliability/order (UDP).
UNIX-domain datagrams are reliable, ordered and duplicate-free on Linux, but still
message-based.

---

## 2. Address structures

`struct sockaddr` is the generic placeholder used in the API; you always fill a
domain-specific struct and cast its pointer.

```c
struct sockaddr {
    sa_family_t sa_family;   // AF_...
    char        sa_data[14];
};
```

### UNIX domain

```c
struct sockaddr_un {
    sa_family_t sun_family;  // AF_UNIX
    char        sun_path[108];  // null-terminated path
};
```

The path is a file-system entry (permissions apply), but the socket lives in RAM,
not on disk. `bind()` fails with `EADDRINUSE` if the path already exists, so
`unlink()`/`remove()` it first. `open()` does not work on a socket path.

### Internet domain (IPv4)

```c
struct in_addr { uint32_t s_addr; };          // network byte order

struct sockaddr_in {
    sa_family_t    sin_family;   // AF_INET
    in_port_t      sin_port;     // network byte order
    struct in_addr sin_addr;     // IPv4 address, network byte order
};
```

Special addresses: `127.0.0.1` loopback (`INADDR_LOOPBACK`), `0.0.0.0` wildcard
(`INADDR_ANY`, bind all interfaces). IPv6: `::1`, `::`.

### Byte order

Network byte order is **big-endian**. Host order can be little-endian (x86).

```c
htons(port)   // host -> network, 16-bit (port)
htonl(x)      // host -> network, 32-bit
ntohs(x)      // network -> host, 16-bit
ntohl(x)      // network -> host, 32-bit
```

Always `htons()` the port. Addresses from `inet_pton` are already in network order.

### Text ↔ binary addresses

```c
int inet_pton(int af, const char *src, void *dst);   // 1 ok, 0 bad, -1 error
const char *inet_ntop(int af, const void *src, char *dst, socklen_t size);
```

`getaddrinfo(host, service, hints, &result)` resolves names and returns a linked
list of `addrinfo`; free it with `freeaddrinfo(result)`. Prefer it for real
programs, but the exam typically gives a literal IP.

---

## 3. Stream sockets: server and client

### Server sequence

```
socket() → bind() → listen() → accept() → read()/write() → close()
```

```c
int sfd = socket(AF_INET, SOCK_STREAM, 0);

struct sockaddr_in addr = {0};
addr.sin_family = AF_INET;
addr.sin_port   = htons(8080);
inet_pton(AF_INET, "0.0.0.0", &addr.sin_addr);

bind(sfd, (struct sockaddr *) &addr, sizeof addr);
listen(sfd, 5);                     // backlog

for (;;) {
    int cfd = accept(sfd, NULL, NULL);   // blocks for a client
    char buf[1024];
    ssize_t r = read(cfd, buf, sizeof buf);
    if (r > 0) {
        write(STDOUT_FILENO, buf, r);
        write(cfd, buf, r);              // echo
    }
    close(cfd);
}
```

* `bind` assigns the local address. A server must bind; a client usually doesn't
  (the kernel picks an ephemeral port).
* `listen(sfd, backlog)` marks the socket passive and sets the queue of pending
  connections. It must be called before `accept`/`connect`.
* `accept` returns a **new** fd for the connection; the listening fd stays open.
  It blocks until a client connects.
* The peer address can be obtained with `accept(sfd, &peer, &len)`.

### Client sequence

```
socket() → connect() → write()/read() → close()
```

```c
int fd = socket(AF_INET, SOCK_STREAM, 0);

struct sockaddr_in addr = {0};
addr.sin_family = AF_INET;
addr.sin_port   = htons(80);
inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

connect(fd, (struct sockaddr *) &addr, sizeof addr);
write(fd, "hello", 5);
char buf[32];
ssize_t r = read(fd, buf, sizeof buf);
write(STDOUT_FILENO, buf, r);
close(fd);
```

`connect` performs the TCP handshake. On error, close the socket and create a new
one before retrying.

### UNIX-domain stream server (the working class example)

```c
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <unistd.h>

struct sockaddr_un addr;
memset(&addr, 0, sizeof addr);
addr.sun_family = AF_UNIX;
strcpy(addr.sun_path, "mysock");       // better: strncpy + explicit '\0'
unlink("mysock");                      // remove stale path

int sfd = socket(AF_UNIX, SOCK_STREAM, 0);
bind(sfd, (struct sockaddr *) &addr, sizeof addr);
listen(sfd, 5);

for (;;) {
    int cfd = accept(sfd, NULL, NULL);
    char buf[32];
    ssize_t r = read(cfd, buf, sizeof buf);
    write(STDOUT_FILENO, buf, r);
    write(cfd, buf, r);                // echo
    close(cfd);
}
```

The client is the same but uses `connect()` instead of
`bind`/`listen`/`accept`.

The teacher's first `stream_server.c` is only a **skeleton**: it declares
`struct sockaddr *addr; socklen_t addr_len;` without initializing them, so
`bind()` would fail. The `_un` and `_in` versions show the real setup.

### `socketpair()`

```c
int sv[2];
socketpair(AF_UNIX, SOCK_STREAM, 0, sv);   // two connected sockets
```

Like `pipe()` but bidirectional, message/stream selectable, and no pathname.
Typically followed by `fork()`.

---

## 4. Datagram sockets (UDP)

No `listen`/`accept`/`connect` required. Each message carries the destination
address; `recvfrom` tells you the sender so you can reply.

```c
ssize_t recvfrom(int fd, void *buf, size_t len, int flags,
                 struct sockaddr *src, socklen_t *addrlen);
ssize_t sendto(int fd, const void *buf, size_t len, int flags,
               const struct sockaddr *dst, socklen_t addrlen);
```

### UNIX-domain datagram echo server (final-exam pattern)

This is exactly the kind of task from a past Assessment II: receive at `/echo`
and send the payload back to the sender.

```c
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <unistd.h>

int main(void) {
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "/echo");
    unlink("/echo");                         // stale path

    int sfd = socket(AF_UNIX, SOCK_DGRAM, 0);
    bind(sfd, (struct sockaddr *) &addr, sizeof addr);

    for (;;) {
        char buf[1024];
        struct sockaddr_un src;
        socklen_t src_len = sizeof src;

        ssize_t r = recvfrom(sfd, buf, sizeof buf, 0,
                             (struct sockaddr *) &src, &src_len);
        if (r < 0) { perror("recvfrom"); return -1; }

        sendto(sfd, buf, r, 0,
               (struct sockaddr *) &src, src_len);   // echo to sender
    }
}
```

A UNIX datagram client must `bind()` its own path if it wants to receive the
reply; otherwise the server has no return address. (Alternatively use
`socketpair`.)

### Internet UDP

Same shape with `sockaddr_in`; `sendto` needs the destination IP/port. No
connection, no reliability, no ordering, possible duplicates/loss.

### UNIX datagram vs Internet datagram (UDP)

| aspect | UNIX domain datagram | Internet datagram (UDP) |
|--------|----------------------|--------------------------|
| address | file-system path | IP address + port |
| scope | same host only | network, any host |
| reliability | reliable, ordered, no duplicates (Linux) | unreliable, unordered, duplicates/loss possible |
| permissions | file permissions on the path | no file permissions; network/firewall rules |
| use case | local IPC, simple, fast | network protocols (DNS, DHCP, games, ...) |

That table is a likely 6-point open question.

---

## 5. HTTP over TCP (the lesson's challenge)

HTTP/1.1 is a text protocol on top of a TCP stream. A request:

```
GET /syspr HTTP/1.1\r\n
Host: tmb.gr\r\n
Connection: close\r\n
\r\n
```

* Request line: method, path, version.
* Headers: `Name: value`.
* An **empty line** (`\r\n\r\n`) ends the header section.
* `Host` is mandatory in HTTP/1.1.
* `Connection: close` tells the server to close after the response, so the
  client's `read()` sees EOF.

A response:

```
HTTP/1.1 200 OK\r\n
Connection: close\r\n
Content-Length: 5\r\n
\r\n
hello
```

`Content-Length` is the body length in bytes. Without `Connection: close`, the
client must parse `Content-Length` (or chunked encoding) instead of reading to EOF.

### Client (`09/http_client.c` style)

```c
int fd = socket(AF_INET, SOCK_STREAM, 0);
struct sockaddr_in addr = {0};
addr.sin_family = AF_INET;
addr.sin_port   = htons(80);
inet_pton(AF_INET, "52.218.49.114", &addr.sin_addr);   // ping tmb.gr
connect(fd, (struct sockaddr *) &addr, sizeof addr);

char *req =
    "GET /syspr HTTP/1.1\r\n"
    "Host: tmb.gr\r\n"
    "Connection: close\r\n"
    "\r\n";
write(fd, req, strlen(req));

char buf[1024];
ssize_t r;
while ((r = read(fd, buf, sizeof buf)) > 0)
    write(STDOUT_FILENO, buf, r);
close(fd);
```

Notes:

* `write(fd, req, strlen(req))` — do **not** send the terminating `'\0'`.
* A hard-coded IP becomes stale; resolve with `getaddrinfo` or `getent hosts`.
* `read()` may return part of the response; loop until 0.
* If the server uses keep-alive, the loop blocks; send `Connection: close`.

### Server (`09/http_server.c` style)

The server reads the request header until the sequence `\r\n\r\n`, using a small
state machine (states `INIT → CR → CRLF → CRLFCR → CRLFCRLF`). It then sends a
fixed response and closes.

```c
const char *resp =
    "HTTP/1.1 200 OK\r\n"
    "Connection: close\r\n"
    "Content-Length: 5\r\n"
    "\r\n"
    "hello";
send(cfd, resp, strlen(resp), 0);
close(cfd);
```

Why a state machine? A single `recv` is not guaranteed to return the whole
request, and the header ends only at the empty line. Reading one byte at a time
is simple and correct for the exercise.

`send`/`recv` are equivalent to `write`/`read` plus flags; `send(..., 0)` is fine.

---

## 6. Common bugs

| bug | consequence |
|-----|-------------|
| uninitialized `sockaddr` / wrong `addrlen` | `bind`/`connect` fails (`EINVAL`) |
| forgetting `htons(port)` | connects to the wrong port |
| binding a UNIX path that still exists | `EADDRINUSE` — `unlink` first |
| using `sizeof(pointer)` as address length | too small; use the struct size |
| no `listen()` before `accept()` | `EINVAL` |
| treating TCP as message-based | messages split/merge |
| not looping on `read`/`recv` | truncated data |
| `write` after peer close | `SIGPIPE` / `EPIPE` |
| forgetting `Host` in HTTP/1.1 | 400 Bad Request |
| reading forever without `Connection: close` | hang |
| `send`ing `strlen+1` | sends the `'\0'` too |
| not closing `cfd` | fd leak; eventually `EMFILE` |

---

## 7. Exam patterns to memorize

### Stream echo server (TCP or UNIX)

```
socket(domain, SOCK_STREAM, 0)
[UNIX: fill sockaddr_un, unlink, bind]
[INET: fill sockaddr_in, htons, inet_pton, bind]
listen(sfd, 5)
loop: cfd = accept(sfd, NULL, NULL); read; write; close(cfd)
```

### Stream client

```
socket; fill address; connect; write request; loop read; close
```

### Datagram echo server (UNIX)

```
socket(AF_UNIX, SOCK_DGRAM, 0); fill sockaddr_un; unlink; bind
loop: recvfrom(sfd, buf, len, 0, &src, &src_len);
      sendto(sfd, buf, r, 0, &src, src_len);
```

### HTTP client

```
connect to port 80; write "GET ... \r\nHost: ...\r\nConnection: close\r\n\r\n";
loop read until 0; write stdout
```

---

## Self-check

1. What do `bind`, `listen`, `accept`, and `connect` each do?
2. Which fd does `accept` return, and what happens to the listening fd?
3. Why must a UNIX socket path be `unlink`ed before `bind`?
4. Why is `htons` needed, and which fields need it?
5. What are the three differences between UNIX datagram and UDP?
6. How does the server know the request header is complete?
7. Why does the HTTP client send `Connection: close`?
8. What does `recvfrom` provide that `recv` does not, and why is it needed for an
   echo server?
