# Lesson 8 — IPC with Pipes and FIFOs

**Goal:** exchange a byte stream between related processes, and use the pipe's
close/EOF behaviour to synchronize processes.

---

## 1. Concepts

IPC = inter-process communication: data exchange **and** synchronization.

Two big families:

| family | how | examples |
|--------|-----|----------|
| data transfer via kernel | `read()`/`write()` | pipe, FIFO, socket, message queue |
| shared memory | direct memory access | POSIX shm, `mmap` |

Pipes and FIFOs are **byte streams**:

* No message boundaries: one `read()` may return 1 byte, or 100, or everything.
* Reads are **destructive** (consumed data disappears).
* Reading is sequential; `lseek()` is not supported.
* If no data is available, `read()` **blocks** (unless `O_NONBLOCK`).
* When all write ends are closed, `read()` returns **0 (EOF)**.
* A pipe is a kernel buffer with limited capacity (Linux: **64 KiB**).
  When full, `write()` blocks until the reader consumes data.
* Writes up to `PIPE_BUF` (Linux: 4096 bytes) are atomic; larger writes may interleave.

### Identifier and handle

| mechanism | identifier | handle |
|-----------|------------|--------|
| pipe | none (anonymous) | two file descriptors |
| FIFO | pathname | file descriptor |
| UNIX socket | pathname | file descriptor |
| Internet socket | IP + port | file descriptor |
| message queue | POSIX name | `mqd_t` |
| semaphore | none / POSIX name | `sem_t *` |
| shared memory | POSIX name | file descriptor + mapping |

A pipe only works between **related** processes (created before `fork()`);
a FIFO works between **any** processes that can access the path.

---

## 2. `pipe()` and `fork()`

```c
int pipe(int fd[2]);   // 0 on success, -1 + errno
```

* `fd[0]` = read end
* `fd[1]` = write end
* Data flows `write(fd[1], ...)` → `read(fd[0], ...)`.

Typical sequence:

```c
int fds[2];
pipe(fds);
pid_t pid = fork();
if (pid == 0) {              // child
    close(fds[0]);           // not reading
    write(fds[1], "hello", 5);
    close(fds[1]);           // EOF for parent
    _exit(0);
}
close(fds[1]);               // parent not writing
char buf[32];
ssize_t r = read(fds[0], buf, sizeof buf);   // blocks until data/EOF
write(STDOUT_FILENO, buf, r);
close(fds[0]);
```

### Why `close()` is mandatory

After `fork()`, both processes hold **both** descriptors. If the parent does not
close its write end, the reader never sees EOF, because at least one write end is
still open. If all read ends are closed and someone writes, the kernel sends
`SIGPIPE`; if ignored, `write()` returns `-1` with `errno == EPIPE`.

### The teacher's `pipe.c`

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void) {
    int fds[2];
    pipe(fds);
    int res = fork();
    if (res == 0) {                 // child
        close(fds[0]);
        write(fds[1], "hello", 5);
        close(fds[1]);              // sends EOF
        exit(0);
    }
    // parent
    close(fds[1]);
    int len = 32;
    char buf[len];                  // VLA (C99)
    int r = read(fds[0], buf, len);
    write(STDOUT_FILENO, buf, r);
    close(fds[0]);                  // optional
    return 0;
}
```

Exam-relevant lines: `pipe(fds)`, `fork()`, child closes `fds[0]`, writes to
`fds[1]`, closes `fds[1]`; parent closes `fds[1]`, reads `fds[0]`.

> `int r = read(...)` should really be `ssize_t`; `write` the returned `r`, not
> a fixed length.

---

## 3. Synchronizing with a pipe (barrier / "all done")

A pipe can work as a **counting barrier** without sending payload: each child
closes its write end when its first phase is done. The parent reads until EOF,
which happens only after the **last** writer closed.

### The teacher's `sync.c`

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    int fds[2];
    pipe(fds);
    for (int i = 0; i < 10; i++) {
        int res = fork();
        if (res == 0) {              // child i
            close(fds[0]);
            sleep(1);                // part 1
            close(fds[1]);           // signal: part 1 done
            sleep(1);                // part 2
            exit(0);
        }
    }
    // parent
    close(fds[1]);                   // parent must not hold a write end
    int len = 1;
    char buf[len];
    int r = read(fds[0], buf, len);  // blocks until EOF
    printf("all done with part 1, r = %d\n", r);   // r == 0
    while (wait(NULL) > 0) {}
    printf("all done with part 2\n");
    return 0;
}
```

Why it works:

1. Every child inherits both ends. Each child closes the read end immediately and
   the write end after part 1.
2. The parent closes its own write end.
3. `read()` blocks until **all** write descriptors are closed → EOF (`r == 0`).
4. Then the parent waits for all children to finish part 2.

Output timing: after ~1 s "all done with part 1", after ~2 s "all done with part 2".

This is the same idea as `pipe_sync.c` from TLPI.

---

## 4. Pipelines with `dup2()` and `exec`

A shell pipeline `ls | wc -l`:

```c
int fds[2];
pipe(fds);

/* child 1: ls, stdout -> pipe write end */
if (fork() == 0) {
    close(fds[0]);
    dup2(fds[1], STDOUT_FILENO);   // stdout now writes into pipe
    close(fds[1]);                 // original fd no longer needed
    char *args[] = { "/usr/bin/ls", NULL };
    execv("/usr/bin/ls", args);
    _exit(127);
}

/* child 2: wc -l, stdin <- pipe read end */
if (fork() == 0) {
    close(fds[1]);
    dup2(fds[0], STDIN_FILENO);    // stdin now reads from pipe
    close(fds[0]);
    char *args[] = { "/usr/bin/wc", "-l", NULL };
    execv("/usr/bin/wc", args);
    _exit(127);
}

/* parent */
close(fds[0]);
close(fds[1]);
wait(NULL);
wait(NULL);
```

`dup2(oldfd, newfd)` makes `newfd` a copy of `oldfd` (closing `newfd` first if
needed). It is the key line the teacher looks for.

### The teacher's `shell.c`

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void) {
    int fds[2];
    pipe(fds);
    int res = fork();
    if (res == 0) {                       // child 1
        close(fds[0]);
        dup2(fds[1], STDOUT_FILENO);
        char *args[] = { "/usr/bin/ls", NULL };
        execv("/usr/bin/ls", args);       // no return
    }
    int res2 = fork();
    if (res2 == 0) {                      // child 2
        close(fds[1]);
        dup2(fds[0], STDIN_FILENO);
        char *args2[] = { "/usr/bin/wc", "-l", NULL };
        execv("/usr/bin/wc", args2);      // no return
    }
    // parent
    close(fds[1]);
    close(fds[0]);
    wait(NULL);
    wait(NULL);
    printf("> \n");
    return 0;
}
```

Notes:

* The teacher's version does not close the *other* end in each child before
  `exec`. It still works because `ls` exits and closes its descriptors, but the
  robust version closes both unused ends.
* Always `NULL`-terminate `argv`.
* `execv` needs an absolute/relative path; `execvp` searches `PATH`.
* After a successful `exec`, the code below never runs; put `perror`/`_exit` there.

---

## 5. FIFOs (named pipes)

A FIFO is a pipe with a **pathname** in the file system. It persists until
`remove()`/`unlink()`. It allows unrelated processes to communicate.

```c
int mkfifo(const char *path, mode_t mode);   // 0 or -1
```

Open semantics (important for the exam):

* `open(path, O_RDONLY)` **blocks** until a writer opens the FIFO.
* `open(path, O_WRONLY)` **blocks** until a reader opens the FIFO.
* `O_RDONLY | O_NONBLOCK` succeeds immediately.
* `O_WRONLY | O_NONBLOCK` fails with `errno == ENXIO` if no reader is present.
* `O_RDWR` on a FIFO is not defined/portable (Linux allows it, but don't rely on it).

Data is still a one-directional byte stream and `read()` returns 0 at EOF.

### Shell demo from class

```sh
$ mkfifo my
$ ls -l my
prw-r--r-- 1 pi pi 0 Nov 12 18:21 my     # 'p' = pipe
$ echo "hello" > my
^C                                        # blocks: no reader yet
$ echo "hello" > my &
[1] 1235
$ cat my
hello                                     # reader opens, writer proceeds
[1]+ Done                    echo "hello" > my
```

The `echo` blocks in `open(O_WRONLY)` until `cat` opens the read end.

### `08/fifo_w.c` (writer)

```c
const char *path = "myfifo";
int fd = open(path, O_WRONLY);          // blocks until reader
char buffer[] = "hello\n";
write(fd, buffer, sizeof buffer);       // includes '\0' in this repo version
close(fd);
```

### `08/fifo_r.c` (reader)

```c
const char *path = "myfifo";
mkfifo(path, S_IRUSR | S_IWUSR);        // create (or EEXIST)
int fd = open(path, O_RDONLY);          // blocks until writer
char buffer[32];
ssize_t r;
while ((r = read(fd, buffer, sizeof buffer)) > 0)
    write(STDOUT_FILENO, buffer, r);
close(fd);
remove(path);
```

Run the reader first (it blocks in `mkfifo`/`open`), then the writer.

### `tee` with a FIFO

```sh
$ mkfifo myfifo
$ wc -l < myfifo &          # blocks in open/read
$ ls -l | tee myfifo | sort -k5n
```

`tee` writes its input both to stdout and to the FIFO.

---

## 6. Non-blocking pipes/FIFOs

```c
int fd = open(path, O_RDONLY | O_NONBLOCK);
```

* `read()` with no data: `-1`, `errno == EAGAIN` (or `EWOULDBLOCK`).
* `write()` with no space: `-1`, `errno == EAGAIN`.
* `write()` with no reader: `-1`, `errno == EPIPE` (+ `SIGPIPE` unless ignored).
* Only writes ≤ `PIPE_BUF` are guaranteed atomic.

Use non-blocking opens to avoid deadlocks when opening several FIFOs in a fixed
order.

---

## 7. `popen()` / `pclose()`

Convenience wrapper around `pipe` + `fork` + `exec`:

```c
FILE *p = popen("ls -l", "r");   // read command's stdout
char line[256];
while (fgets(line, sizeof line, p) != NULL)
    fputs(line, stdout);
pclose(p);                       // wait for the child
```

Mode `"w"` writes to the command's stdin. `pclose` returns the child status.
(Used in the `psax.c` curses demo.)

---

## 8. Common bugs

| bug | consequence |
|-----|-------------|
| parent keeps `fds[1]` open | reader never sees EOF, blocks forever |
| child keeps `fds[0]` open | harmless for EOF, but leaks |
| forgetting `close(fds[1])` in every child | EOF never arrives |
| reading a fixed size and printing with `%s` | no `'\0'`, garbage |
| using `lseek()` on a pipe | `ESPIPE` |
| assuming message boundaries | one `read` may split/merge writes |
| writing > `PIPE_BUF` concurrently | interleaved data |
| SIGPIPE kills the process | ignore it or handle `EPIPE` |
| FIFO not removed | `EEXIST` on next `mkfifo`; stale path |

---

## 9. Exam patterns to memorize

### A. Parent → child (or child → parent) message

```
pipe(fds) → fork → close unused end in each process → write → close → read
```

### B. Wait until all children finished phase 1

```
all children close read end; work; close write end
parent closes write end; read() until 0; then wait()
```

### C. `cmd1 | cmd2`

```
pipe; fork; child1 dup2(write, STDOUT); exec cmd1
      fork; child2 dup2(read, STDIN);  exec cmd2
      parent close both; wait twice
```

### D. FIFO writer/reader

```
mkfifo(path, S_IRUSR|S_IWUSR); open(path, O_WRONLY/O_RDONLY); read/write; close
```

---

## Self-check

1. What are the two file descriptors returned by `pipe()`, and which is which?
2. Why does the parent have to close the write end before reading until EOF?
3. What does `read()` return when the last writer closes? What if data is still
   buffered?
4. Why does `echo "hello" > myfifo` block in the shell demo?
5. What is the difference between a pipe and a FIFO regarding process
   relationship and lifetime?
6. Which three calls implement `ls | wc -l`? What does `dup2` do exactly?
7. What happens on `write()` after all readers closed? How do you detect it?
