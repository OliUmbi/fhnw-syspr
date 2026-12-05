# Assessment II — Exam Guide

This guide is based on the public module material and the public past papers
linked in [`13/README.md`](../13/README.md). The personal midterm PDF/result is
not included.

---

## 1. What the final covers

The final is **cumulative in practice**:

* **Main focus:** lessons **8–12**
  * 8 pipes/FIFOs
  * 9 sockets (UNIX + Internet, stream + datagram, HTTP)
  * 10 POSIX IPC (message queues, semaphores, shared memory)
  * 11 time
  * 12 terminals/PTYs
* **Also appears:** lesson **6 threads/synchronization** (e.g. sleepsort, taxi
  semaphore, mutex trylock).
* Foundations (C, files, processes, signals) are assumed, not re-taught.
* Lesson 14 (GPIO/UART) is an outlook; know the concepts but expect less weight.

---

## 2. Format and scoring

From the public Assessment II papers:

* **90 points**, about **10 pages**, written directly on the exam sheets.
* **Allowed aid:** **one A4 sheet, handwritten summary**. (Assessment I allowed
  typed notes in Courier New ≥16 pt; the final is handwritten.)
* Not allowed: slides, books, computer, phone, communication, AI.
* **Multiple response:** mark Ja/Nein; +1 for correct, −1 for wrong, no mark = 0;
  a question never scores below 0. **If unsure, leave it blank.**
* **Open questions:** correctness, completeness, **brevity**.
* **Programming tasks:** the **idea/sketch** and the **implementation** are both
  graded. The signatures are given; includes and most error handling are omitted.
* If something is unclear, write your assumption on the sheet.

### Typical structure (public HS25 paper)

| # | Topic | Task type | Points |
|---|-------|-----------|--------|
| 1 | Threads | `sleepsort` | 16 |
| 2 | Pipes | parent → child word, print | 14 |
| 3 | Sockets | UNIX datagram echo server `/echo` | 14 |
| 4 | Sockets | 3 differences UNIX datagram vs UDP | 6 |
| 5 | FIFOs | multiple response | 4 |
| 6 | Semaphores | 7 people, taxi with 3 seats | 14 |
| 7 | Time | "tomorrow 00:00:00" | 12 |
| 8 | Time | explain real/user/sys of a, b, c | 8 |
| 9 | Terminals | PTY multiple response | 4 |

Use this as a rehearsal, not a promise. Other years may ask message queues,
shared memory, HTTP, or curses.

---

## 3. How to write a programming answer

Use this template on the exam sheet:

```
Idee: <one sentence: which calls, in which order, who blocks/waits>
Code:
    <short C, includes omitted, check the important return values>
```

Example "Idee" for a pipe task:

> Create a pipe, fork, close the unused ends in parent and child, the parent
> writes the word and closes the write end, the child reads until EOF and writes
> the bytes to stdout.

That sentence alone earns partial credit even if the code has a small bug.

---

## 4. Model solutions for likely tasks

### 4.1 Threads — `sleepsort` (past final)

Sort numbers by sleeping `n` seconds in a thread per number.

```c
void *start(void *arg) {
    int n = *((int *) arg);
    sleep(n);
    printf("%d\n", n);
    free(arg);
    return NULL;
}

int main(int argc, char *argv[]) {
    for (int i = 1; i < argc; i++) {
        int *n = malloc(sizeof(int));
        *n = atoi(argv[i]);
        pthread_t t;
        pthread_create(&t, NULL, start, n);
        pthread_detach(t);
    }
    pthread_exit(NULL);      // keep main alive until all threads finish
}
```

Why `pthread_exit(NULL)` in `main`: returning from `main` terminates all threads,
so the output would be incomplete. Detached threads are cleaned up automatically.
(A join loop with an array of `pthread_t` is equally correct.)

Exam lines: `malloc` per argument (each thread needs its own value), `atoi`,
`pthread_create`, `sleep(n)`, `printf`, `pthread_detach` or `pthread_join`,
`pthread_exit` in main.

### 4.2 Pipe — parent sends a word to the child (past final)

```c
int fds[2];
pipe(fds);

pid_t pid = fork();
if (pid == 0) {                    // child
    close(fds[1]);                 // not writing
    char buf[256];
    ssize_t r;
    while ((r = read(fds[0], buf, sizeof buf)) > 0)
        write(STDOUT_FILENO, buf, r);
    close(fds[0]);
    exit(0);
}

/* parent */
close(fds[0]);                     // not reading
char *word = argv[1];
write(fds[1], word, strlen(word));
close(fds[1]);                     // EOF for child
wait(NULL);
```

Exam lines: `pipe`, `fork`, child closes write end, parent closes read end,
`write` with `strlen` (no `'\0'`), `close` write end, child reads and writes to
`STDOUT_FILENO`.

If the task says "read once", a single `read` is accepted; the loop is the robust
version.

### 4.3 UNIX datagram echo server at `/echo` (past final)

```c
int main(void) {
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof addr);
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "/echo");
    unlink("/echo");                       // remove stale socket

    int sfd = socket(AF_UNIX, SOCK_DGRAM, 0);
    bind(sfd, (struct sockaddr *) &addr, sizeof addr);

    for (;;) {
        char buf[1024];
        struct sockaddr_un src;
        socklen_t src_len = sizeof src;

        ssize_t r = recvfrom(sfd, buf, sizeof buf, 0,
                             (struct sockaddr *) &src, &src_len);
        sendto(sfd, buf, r, 0,
               (struct sockaddr *) &src, src_len);
    }
}
```

Exam lines: `AF_UNIX` + `SOCK_DGRAM`, fill `sun_family`/`sun_path`, `unlink`,
`bind`, loop `recvfrom` with source address, `sendto` back to `src`, `src_len`.

Why `recvfrom` is essential: it returns the sender's address, which `sendto` needs
for the reply. A client that wants the reply must bind its own path (or use
`socketpair`).

### 4.4 Three differences UNIX datagram vs UDP (past final)

Write three short pairs:

1. **Address/scope:** UNIX uses a file-system path on the same host; UDP uses an
   IP address + port and can cross the network.
2. **Reliability/order:** UNIX datagrams are reliable, ordered and duplicate-free
   on Linux; UDP can lose, reorder or duplicate packets.
3. **Access control:** UNIX datagrams are protected by file permissions on the
   path; UDP has no file permissions (firewall/network rules instead).

### 4.5 FIFO multiple response (past final)

| statement | answer | reason |
|-----------|--------|--------|
| Processes can exchange data over multiple FIFOs. | **Yes** | a process can open several FIFOs |
| FIFOs are message-based. | **No** | byte stream, no message boundaries |
| A FIFO allows bidirectional exchange. | **No** | one FIFO is unidirectional; use two |
| `write()` on a FIFO blocks until the other side is ready. | **No** (precise reading) | `open()` blocks for the peer; `write()` blocks only when the buffer is full, and gets `SIGPIPE`/`EPIPE` if no reader. If the question only means “the FIFO synchronizes reader and writer”, a lenient reading could be Yes — but the precise mechanism is `open()`. |

### 4.6 Semaphore — 7 people, taxi with 3 seats (past final)

Exactly 3 must succeed and print `got in!`; the other 4 print `too late`.

```c
sem_t seats;

void *person(void *arg) {
    if (sem_trywait(&seats) == 0) {
        printf("got in!\n");
    } else {
        printf("too late\n");
    }
    return NULL;
}

int main(void) {
    sem_init(&seats, 0, 3);
    pthread_t t[7];
    for (int i = 0; i < 7; i++)
        pthread_create(&t[i], NULL, person, NULL);
    for (int i = 0; i < 7; i++)
        pthread_join(t[i], NULL);
    sem_destroy(&seats);
}
```

Key: `sem_trywait`, **not** `sem_wait`. `sem_wait` would block the other 4 instead
of printing `too late`. `sem_init(..., 0, 3)` = unnamed, thread-shared, 3 seats.
Do **not** `sem_post` in the person: the seats are taken for the rest of the run.

### 4.7 Time — "tomorrow 00:00:00" (past final)

```c
time_t now = time(NULL);
struct tm *tm = localtime(&now);
tm->tm_mday += 1;                  // tomorrow
tm->tm_hour = 0;
tm->tm_min  = 0;
tm->tm_sec  = 0;
tm->tm_isdst = -1;                 // let mktime handle DST
time_t tomorrow = mktime(tm);      // normalizes the date
printf("%s", ctime(&tomorrow));    // default OS format, includes '\n'
```

Exam lines: `time`, `localtime`, modify `tm_mday`, reset h/m/s, `mktime`,
`ctime`. `mktime` normalizes month/day overflow; `ctime` prints local time in the
`date` format.

### 4.8 Time measurement — explain a, b, c (past final)

* **(a) `sleep(3)`** — real ≈ 3 s, user ≈ 0, sys ≈ 0. The process is blocked;
  it consumes no CPU.
* **(b) `while (n--) {}`** — real ≈ 3 s, user ≈ 3 s, sys ≈ 0. Pure user-mode
  computation; the CPU is busy.
* **(c) `while (time(NULL) - t0 < 3) {}`** — real ≈ 3 s, user < 1 s, sys > 2 s.
  A tight loop of `time()` **syscalls**; most time is spent in kernel mode.

General rule: **real** is wall-clock; **user** is your code; **sys** is kernel
work on your behalf. `real ≥ user + sys` for a single-threaded process.

### 4.9 PTY multiple response (past final)

| statement | answer | reason |
|-----------|--------|--------|
| Connects keyboard hardware directly to a user-space process. | **No** | kernel TTY driver/line discipline in between |
| Master and several subordinate devices. | **No** | one master, one subordinate per PTY |
| Lets a user-space process "type" characters. | **Yes** | emulator writes to master |
| Enables terminal-oriented programs over SSH. | **Yes** | sshd allocates a PTY |

### 4.10 Message queue — send and receive

```c
struct mq_attr attr = {0};
attr.mq_maxmsg  = 10;
attr.mq_msgsize = 256;

mqd_t q = mq_open("/q", O_CREAT | O_RDWR, S_IRUSR | S_IWUSR, &attr);

/* sender */
mq_send(q, "hello", 5, 1);          // priority 1

/* receiver */
char buf[256];
unsigned int prio;
ssize_t r = mq_receive(q, buf, sizeof buf, &prio);
write(STDOUT_FILENO, buf, r);       // not NUL-terminated

mq_close(q);
mq_unlink("/q");
```

Exam lines: zeroed `mq_attr`, `mq_maxmsg`/`mq_msgsize`, `mq_open` flags/mode,
`mq_send` with length and priority, `mq_receive` with `mq_msgsize` buffer and
priority pointer, `write` the returned length.

### 4.11 Shared memory — write and read

```c
/* writer */
int fd = shm_open("/shm", O_CREAT | O_RDWR, S_IRUSR | S_IWUSR);
ftruncate(fd, sizeof(int));          // object starts at size 0
int *p = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
              MAP_SHARED, fd, 0);
*p = 42;

/* reader */
int fd2 = shm_open("/shm", O_RDWR, 0);
int *q = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
              MAP_SHARED, fd2, 0);
printf("%d\n", *q);

/* cleanup */
munmap(p, sizeof(int)); close(fd); shm_unlink("/shm");
```

Exam lines: `shm_open` name/flags/mode, `ftruncate`, `mmap` with `MAP_SHARED`,
direct pointer access, `shm_unlink`.

### 4.12 Named semaphore — two processes

```c
sem_unlink("/sem");
sem_t *sem = sem_open("/sem", O_CREAT | O_EXCL, S_IRUSR | S_IWUSR, 3);
if (sem == SEM_FAILED) { perror("sem_open"); return -1; }

sem_wait(sem);      // P: block at 0
/* critical section */
sem_post(sem);      // V: wake a waiter

sem_close(sem);
sem_unlink("/sem");
```

Exam lines: `O_CREAT` + mode + initial value, compare to `SEM_FAILED`, `sem_wait`
/`sem_post`, `sem_close` + `sem_unlink`.

### 4.13 FIFO writer/reader

```c
/* writer */
mkfifo("myfifo", S_IRUSR | S_IWUSR);       // may fail with EEXIST
int fd = open("myfifo", O_WRONLY);         // blocks for a reader
write(fd, "hello", 5);
close(fd);

/* reader */
int fd = open("myfifo", O_RDONLY);         // blocks for a writer
char buf[32];
ssize_t r;
while ((r = read(fd, buf, sizeof buf)) > 0)
    write(STDOUT_FILENO, buf, r);
close(fd);
remove("myfifo");
```

### 4.14 HTTP client / server

Client:

```c
int fd = socket(AF_INET, SOCK_STREAM, 0);
struct sockaddr_in a = {0};
a.sin_family = AF_INET;
a.sin_port   = htons(80);
inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
connect(fd, (struct sockaddr *) &a, sizeof a);

char *req = "GET / HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n";
write(fd, req, strlen(req));

char buf[1024];
ssize_t r;
while ((r = read(fd, buf, sizeof buf)) > 0)
    write(STDOUT_FILENO, buf, r);
close(fd);
```

Server:

```c
/* after socket/bind/listen/accept */
char *resp =
    "HTTP/1.1 200 OK\r\n"
    "Connection: close\r\n"
    "Content-Length: 5\r\n"
    "\r\n"
    "hello";
write(cfd, resp, strlen(resp));
close(cfd);
```

Exam lines: `socket`, `htons`, `inet_pton`, `connect`/`bind`/`listen`/`accept`,
`\r\n\r\n`, `Host`, `Connection: close`, `Content-Length`, loop read until 0.

---

## 5. Checklist: lines the corrector is looking for

### Pipes/FIFOs
- [ ] `pipe(fds)`, `fork()`
- [ ] close the unused end in **both** processes
- [ ] write `strlen(s)` bytes (no `'\0'`)
- [ ] close the write end to send EOF
- [ ] read until 0 / loop
- [ ] `mkfifo`, `open` with the right direction

### Sockets
- [ ] `socket(domain, type, 0)`
- [ ] fill `sockaddr_un`/`sockaddr_in`, `memset`
- [ ] `unlink` UNIX path before `bind`
- [ ] `htons(port)` and `inet_pton`
- [ ] `bind`/`listen`/`accept` order (stream)
- [ ] `recvfrom` source address + `sendto` reply (datagram)
- [ ] HTTP `\r\n`, blank line, `Host`, `Connection: close`, `Content-Length`

### POSIX IPC
- [ ] `mq_attr` zeroed, `mq_maxmsg`/`mq_msgsize`
- [ ] `mq_send` length + priority; `mq_receive` buffer + priority
- [ ] `sem_init`/`sem_open` with initial value; `sem_wait`/`sem_post`
- [ ] `SEM_FAILED`, not `NULL`
- [ ] `shm_open`, `ftruncate`, `mmap(..., MAP_SHARED, ...)`, `shm_unlink`

### Time
- [ ] `time(NULL)`, `localtime`/`gmtime`, `mktime`
- [ ] reset h/m/s, `tm_mday += 1`, `tm_isdst = -1`
- [ ] `ctime`/`asctime`/`strftime`, buffer + `'\0'`
- [ ] `times()` differences, `sysconf(_SC_CLK_TCK)`
- [ ] real vs user vs sys explanation

### Threads
- [ ] `pthread_create(&t, NULL, start, arg)`
- [ ] one heap value per thread argument
- [ ] `pthread_join` or `pthread_detach`
- [ ] `pthread_exit` in main if detached
- [ ] `sem_trywait` for "too late", `sem_wait` for blocking
- [ ] `while` around `pthread_cond_wait`

### Terminals
- [ ] `tcgetattr` → modify → `tcsetattr` → restore
- [ ] `~ECHO`, `~ICANON`, `ISIG`
- [ ] `VMIN`/`VTIME`
- [ ] `isatty`/`ttyname`
- [ ] curses `initscr`/`refresh`/`getch`/`endwin`
- [ ] PTY master/subordinate, one each

---

## 5.5 System-interaction questions to be able to answer

These are the “do you understand what the code does to the system?” questions.

| question | one-line answer |
|----------|-----------------|
| What does `read()` do on an empty pipe? | blocks until data arrives or all write ends close |
| Why does closing the write end produce EOF? | the kernel counts open write descriptors; at zero, `read` returns 0 |
| What does `fork()` copy and what is shared? | address space is copy-on-write; fds are duplicated and share the open file description/offset |
| What does `exec()` replace? | text, data, heap, stack; open fds stay open unless `O_CLOEXEC`; no return on success |
| What does `wait()` return? | PID of a terminated child and its status; `-1`/`ECHILD` when no child is left |
| What does `accept()` return? | a new fd connected to the client; the listening fd stays open |
| Why `unlink()` before `bind()` on a UNIX socket? | the path still exists; `bind` fails with `EADDRINUSE` |
| Why `htons()`? | network byte order is big-endian; the host may be little-endian |
| What does `recvfrom()` provide that `recv()` does not? | the sender's address, needed for `sendto()` in an echo server |
| What does `mq_send()` do when the queue is full? | blocks (or `EAGAIN` with `O_NONBLOCK`) |
| Why does `sem_wait()` block? | the value is 0; `sem_post()` increments and wakes a waiter |
| What does `mmap(..., MAP_SHARED, ...)` change? | the mapping uses the same physical pages; writes are visible to other mappers |
| Why `ftruncate()` after `shm_open()`? | a new shared-memory object has size 0 |
| What does `mktime()` do? | normalizes out-of-range `struct tm` fields, fills `tm_wday`/`tm_yday`, returns `time_t` |
| Why can two `ctime()` results overwrite each other? | it returns a pointer to a reused static buffer |
| What does the terminal line discipline do? | input preprocessing/editing, echo, signal chars, output postprocessing |
| What is a PTY? | a master/subordinate pair with a line discipline; the emulator runs in user space |
| What does `times()` measure? | CPU clock ticks; children's times appear in `tms_cutime`/`cstime` after `wait` |

---

## 6. Common mistakes that cost easy points

1. **Forgetting to close the pipe write end** → read blocks forever.
2. **Writing `strlen(s)+1`** → sends the `'\0'`.
3. **Forgetting `htons`** → wrong port.
4. **Using `sockaddr_un` without `unlink`** → `EADDRINUSE`.
5. **`sem_wait` instead of `sem_trywait`** for a "too late" task.
6. **Comparing `sem_open` to `NULL`** instead of `SEM_FAILED`.
7. **Forgetting `ftruncate`** before using shared memory.
8. **Using `MAP_PRIVATE`** and wondering why the other process sees nothing.
9. **Returning from `main` with detached threads** → output incomplete.
10. **Not resetting `tm_hour/min/sec`** in a "midnight" task.
11. **Using `%s` on `read()` data** without `'\0'`.
12. **Printing `ttyname` without checking `NULL`**.
13. **Only one `wait()` for several children** → zombies / incomplete timing.
14. **Not writing the "Idee"** → losing the sketch points.

---

## 7. Time management

* Read all questions first (2 min).
* Do the programming tasks you know best first (they carry the most points).
* For each program: write the idea, then the calls in order, then the details
  (`close`, `NULL`, `htons`, `MAP_SHARED`).
* Leave multiple-response questions for the end; if unsure, **leave blank**
  (no mark = 0, wrong mark = −1).
* Keep answers short. The corrector rewards correctness and brevity, not prose.
* Reserve 5 minutes to check: semicolons, `NULL` terminators, return values,
  and that every opened fd is closed.

---

## 8. Practice plan (last days)

1. Re-type these from memory, no notes:
   * parent→child pipe
   * `ls | wc -l`
   * UNIX datagram echo
   * sleepsort
   * taxi semaphore
   * tomorrow
2. Explain out loud: pipe EOF, `accept` vs `listen`, `sem_wait` vs `trywait`,
   `mktime` normalization, real/user/sys.
3. Do the public past papers linked in [`13/README.md`](../13/README.md) under
   time pressure.
4. Build your **one A4 handwritten sheet** from the checklists above; see
   `assessment-2-guide.md` §9 for a layout.

---

## 9. What to put on the one A4 sheet (for later)

Because the final allows **one handwritten A4 page**, prioritize:

* signatures and return conventions (one line each),
* the 4–5 canonical code skeletons (pipe, socket stream, datagram echo, mq,
  sem, shm, time),
* flag/constant tables (`O_*`, `S_*`, `PROT_*`, `MAP_*`, `AF_*`, `SOCK_*`,
  `SEEK_*`, `TCSA*`, `VMIN/VTIME`),
* the real/user/sys explanation and `times()` lines,
* the "gotchas" list (close ends, `htons`, `unlink`, `SEM_FAILED`, `ftruncate`,
  `MAP_SHARED`, `pthread_exit`).

Write it by hand, in small but legible writing, and rehearse using only that
sheet. The sheet is a memory aid, not a textbook.

---

## 10. Public past papers

The module links past Assessment II papers (FS26, HS25, FS25, HS24, ...) in
[`13/README.md`](../13/README.md). Use them as timed practice. They are public
course material; the personal exam and result are not part of this repository.
