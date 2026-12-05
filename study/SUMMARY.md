# syspr — Condensed Summary

One-file revision sheet. The detailed explanations are in the module notes; the
interactive version is [`index.html`](index.html).

**Final focus:** 08 pipes/FIFOs, 09 sockets, 10 POSIX IPC, 11 time, 12 terminals
(+ 06 threads). 90 points, one handwritten A4 sheet allowed.

---

## 00–07 — the assumed basics

| topic | remember |
|-------|----------|
| C | `char` 1, `int` 4, `long` 8, `size_t` unsigned, `ssize_t` signed; strings end in `'\0'`; locals are garbage, globals/static zero |
| files | `open` → fd, `read` (0=EOF), `write`, `close`, `lseek`; `O_CREAT/O_TRUNC/O_APPEND/O_EXCL`; errors `-1` + `errno` |
| processes | `fork` (child 0, parent PID), `exec*` (no return), `wait`, `WEXITSTATUS`; child gets copies of globals, shared fd offsets |
| memory | text / data / bss / heap↑ (`sbrk`) / stack↓; unmapped → `SIGSEGV` |
| signals | `signal`/`sigaction`, handler sets `volatile sig_atomic_t`; `alarm`, `pause`, `kill`; `SIGINT`=2, `SIGTSTP`=20 |
| threads | shared globals/heap/fds; private stack/`errno`; mutex + cond (`while`, not `if`) |

---

## 08 — Pipes & FIFOs

* `pipe(fds)`: `fds[0]` read, `fds[1]` write; byte stream, no boundaries; Linux buffer 64 KiB; `PIPE_BUF` 4096 atomic.
* `read` blocks when empty, returns **0 at EOF** when all write ends close.
* After `fork`, close the unused end in **both** processes.
* Write to closed read end → `SIGPIPE` / `EPIPE`.

```c
pipe(fds); pid = fork();
if (pid == 0) { close(fds[1]); r = read(fds[0], buf, n); write(1, buf, r); exit(0); }
close(fds[0]); write(fds[1], s, strlen(s)); close(fds[1]); wait(NULL);
```

* **Barrier:** every child closes its write end after phase 1; parent closes its
  write end and `read` blocks until EOF (`r == 0`), then `wait`.
* **Pipeline:** `dup2(fds[1], STDOUT_FILENO)` in child 1 → `exec`; `dup2(fds[0],
  STDIN_FILENO)` in child 2 → `exec`; parent closes both, `wait` twice.
* **FIFO:** `mkfifo(path, S_IRUSR|S_IWUSR)`; `open(O_RDONLY)`/`open(O_WRONLY)`
  blocks for the peer; `O_NONBLOCK` avoids it (`ENXIO` for write with no reader).
  One direction per FIFO; byte stream, not messages.

---

## 09 — Sockets

* `socket(domain, type, 0)`: `AF_UNIX` (path) or `AF_INET` (IP+port);
  `SOCK_STREAM` (TCP, byte stream) or `SOCK_DGRAM` (UDP, messages).
* Server: `socket → bind → listen → accept → read/write → close`.
  Client: `socket → connect → write/read → close`.
* `accept` returns a **new** fd; listening fd stays open.
* `htons(port)`; `inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr)`.
* UNIX path: `unlink` before `bind` (`EADDRINUSE`).
* Datagram: `recvfrom` gives sender address; `sendto` replies to it.
* HTTP: request ends with `\r\n\r\n`; `Host` mandatory; `Content-Length`; use
  `Connection: close` to read until EOF.

```c
/* UNIX datagram echo */
socket(AF_UNIX, SOCK_DGRAM, 0);
addr.sun_family = AF_UNIX; strcpy(addr.sun_path, "/echo"); unlink("/echo");
bind(sfd, (struct sockaddr*)&addr, sizeof addr);
for (;;) {
    socklen_t sl = sizeof src;
    ssize_t r = recvfrom(sfd, buf, sizeof buf, 0, (struct sockaddr*)&src, &sl);
    sendto(sfd, buf, r, 0, (struct sockaddr*)&src, sl);
}
```

**UNIX datagram vs UDP:** path vs IP+port; same host vs network; reliable/ordered
vs loss/reorder/duplicates; file permissions vs none.

---

## 10 — POSIX IPC

* Names start with `/`, no other `/`. Objects persist until `*_unlink`.
* **Message queue:** `mq_open(name, flags, mode, &attr)`; `attr.mq_maxmsg`,
  `attr.mq_msgsize`; `mq_send(mqd, msg, len, prio)` (higher prio first);
  `mq_receive(mqd, buf, size, &prio)` returns bytes, no NUL guarantee.
* **Semaphore:** `sem_init(&s, 0, n)` (threads) or `sem_open(name,
  O_CREAT|O_EXCL, mode, n)` (processes); `sem_wait` P (blocks at 0), `sem_post`
  V (wakes); `sem_getvalue` (Linux 0 if waiters); `sem_unlink`/`sem_destroy`.
  Use `sem_trywait` when losers must print “too late”.
* **Shared memory:** `shm_open(name, O_CREAT|O_RDWR, mode)` → `ftruncate(fd,
  size)` → `mmap(NULL, size, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0)`; direct
  pointer access; `munmap` + `shm_unlink`. No built-in sync → use a semaphore
  (`sem_init(&s->lock, 1, 1)`).

---

## 11 — Time

* `time_t` = seconds since 1970-01-01 UTC; `struct tm` = broken-down
  (`tm_mon` 0–11, `tm_year` since 1900, `tm_isdst`).
* `time` → `localtime`/`gmtime` → `mktime`/`strftime`/`ctime`/`asctime`.
* `ctime`/`asctime`/`gmtime`/`localtime` use **static buffers**; copy/print now.
* `mktime` normalizes out-of-range fields; set `tm_isdst = -1`.
* `strftime(buf, size, "%Y-%m-%dT%H:%M:%SZ", gmtime(&t))` = ISO 8601 UTC.
* `times(&tms)` → ticks; `sysconf(_SC_CLK_TCK)`; only deltas. `tms_utime` user,
  `tms_stime` sys, `tms_cutime`/`cstime` children after `wait`.
* real = wall clock; user = your code; sys = kernel work. `sleep` → real only;
  busy loop → user; `time()` loop → mostly sys.

```c
time_t now = time(NULL);
struct tm *tm = localtime(&now);
tm->tm_mday++; tm->tm_hour = tm->tm_min = tm->tm_sec = 0;
tm->tm_isdst = -1;
time_t tomorrow = mktime(tm);
printf("%s", ctime(&tomorrow));
```

---

## 12 — Terminals

* TTY driver + line discipline: input processing, echo, control chars, output
  postprocessing.
* `tcgetattr` → modify `struct termios` → `tcsetattr`; restore the backup.
* `c_lflag`: `ICANON`, `ECHO`, `ISIG`; `c_cc`: `VINTR`, `VEOF`, `VMIN`, `VTIME`.
* Canonical = line-buffered; noncanonical = per character. `VMIN`/`VTIME`:
  0/0 poll, >0/0 block for N, 0/>0 timeout, >0/>0 N + inter-byte timeout.
* curses: `initscr`, `cbreak`, `noecho`, `refresh`, `printw`, `getch`, `endwin`;
  `start_color` + `init_pair` + `attrset(COLOR_PAIR(n))`.
* PTY: one master (emulator/sshd) + one subordinate (`/dev/pts/N`); emulation in
  user space; enables terminal programs over SSH.

---

## 06 — Threads (also in the final)

```c
pthread_create(&t, NULL, start, arg);   /* start: void *start(void *) */
pthread_join(t, &ret);                  /* or pthread_detach(t) */
pthread_exit(NULL);                     /* keep main alive for detached threads */
```

* One heap value per thread argument; return a heap pointer if needed.
* Mutex: `PTHREAD_MUTEX_INITIALIZER`, `lock`/`unlock`; `trylock` → `EBUSY`.
* Cond: `while (cond) pthread_cond_wait(&cv, &m);` signal the other condition.
* **sleepsort:** thread per number, `sleep(n)`, print; `pthread_exit(NULL)` in main.
* **Taxi:** `sem_init(&seats, 0, 3)`; `sem_trywait` → 3 “got in”, 4 “too late”;
  no `sem_post`.

---

## Exam patterns / checklist

| task | lines |
|------|-------|
| pipe message | `pipe`, `fork`, close unused ends, `write(strlen)`, close write, `read` until 0 |
| pipe barrier | children close write after phase 1; parent closes write, reads EOF, `wait` |
| pipeline | `dup2` to `STDOUT`/`STDIN`, `execv` with `NULL`-terminated `argv` |
| FIFO | `mkfifo`, correct `open` direction, byte stream |
| stream socket | `socket`, `bind`, `listen`, `accept`; client `connect`; `htons` |
| datagram echo | `socket`, `bind`, `recvfrom` source, `sendto` back |
| HTTP | `\r\n\r\n`, `Host`, `Content-Length`, `Connection: close` |
| mq | zeroed `mq_attr`, `mq_open`, `mq_send` prio, `mq_receive` size |
| sem | `sem_init`/`sem_open` value, `wait`/`post`, `SEM_FAILED` |
| shm | `shm_open`, `ftruncate`, `mmap(MAP_SHARED)`, `shm_unlink` |
| time | `time`, `localtime`, `mktime`, reset h/m/s, `ctime` |
| terminals | `tcgetattr`/`tcsetattr`, `~ECHO`, restore; PTY one-to-one |

**Top mistakes:** missing `close` (no EOF), `strlen+1`, missing `htons`, stale
UNIX path, `sem_wait` instead of `sem_trywait`, `NULL` instead of `SEM_FAILED`,
missing `ftruncate`, `MAP_PRIVATE`, `main` returns with detached threads,
unreset `tm_hour/min/sec`, `%s` without NUL, one `wait` for many children.

**Write the Idee first.** Then the calls in order. Then the details.
