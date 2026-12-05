# Lessons 0–7 — Foundations (Assessment I recap)

This is the prerequisite material. It is kept short because Assessment II focuses
on 8–12, but threads (6) and the C/file/process basics still appear in the final.

---

## 0. What system programming is

* C + POSIX + Linux system calls.
* A **system call** is a controlled entry into the kernel:
  1. User code calls a glibc wrapper.
  2. The wrapper puts the syscall number and arguments in registers.
  3. It executes a trap/`syscall` instruction (user mode → kernel mode).
  4. The kernel validates arguments, performs the operation, and returns a value.
  5. The wrapper stores `errno` on failure and returns `-1`.
* Reasons to use syscalls directly: file I/O, processes, signals, IPC, sockets,
  terminals, time, devices.
* Man pages: `man 2 open` (syscall), `man 3 printf` (library).

---

## 1. C essentials

### Types and sizes (x86-64 Linux / Raspberry Pi 64-bit)

| type | bytes | notes |
|------|-------|-------|
| `char` | 1 | always 1; `signed`/`unsigned` is implementation-defined |
| `short` | 2 | |
| `int` | 4 | usually 32-bit |
| `long` | 8 | 8 on 64-bit Linux, 4 on 32-bit |
| `long long` | 8 | |
| `float` | 4 | |
| `double` | 8 | |
| `size_t` | 8 | unsigned, result of `sizeof` |
| `ssize_t` | 8 | signed size, result of `read`/`write` |
| `off_t` | 8 | file offset |
| `pid_t` | 4 | process id |
| `time_t` | 8 | seconds since epoch |
| `clock_t` | 8 | clock ticks |

`sizeof(char) == 1` by definition. `sizeof` returns `size_t`, print with `%zu`.

### `printf` formats

| format | type |
|--------|------|
| `%c` | `char` / `int` |
| `%d` | `int` |
| `%ld` | `long` |
| `%zu` | `size_t` |
| `%f` / `%lf` | `double` (both work in `printf`) |
| `%Lf` | `long double` |
| `%s` | `char *` |
| `%p` | `void *` |
| `%x` | hex `unsigned int` |

### Strings, arrays, pointers

```c
char s[] = "hoi";      // {'h','o','i','\0'}  -> 4 bytes
char *p  = "hoi";      // pointer to string literal (read-only)
size_t n = strlen(s);  // 3, without '\0'

int a[] = {3, 1, 4};
int *q = a;            // == &a[0]
q[1] == *(q + 1) == 1; // pointer arithmetic in sizeof(int) steps
```

A C string is a `char` array terminated by `'\0'`. `read()` does **not**
terminate; add `buf[r] = '\0'` before printing with `%s`.

### Structs, unions, typedefs

```c
struct point { int x, y; };
struct point p = {3, 2};
p.x = 7;
struct point *pp = &p;
pp->y = 0;             // == (*pp).y

typedef struct point Point;   // now "Point" is a type name
union variant { int i; float f; };  // all members share storage
```

Bit-fields and unions are used to inspect byte/bit layouts (endianness demo).

### Functions and function pointers

```c
int add(int a, int b) { return a + b; }
int (*op)(int, int) = add;    // exact type
int r = op(2, 3);             // 5
```

The type must match exactly: `int f(int)` is not `int (*)(int, int)`.
Passing a function pointer lets you write `map(array, len, inc)`.

### Scope and storage

| declaration | lifetime | initial value |
|-------------|----------|---------------|
| local automatic | block/function | garbage |
| `static` local | whole program | zero once |
| global | whole program | zero |
| `static` global/function | whole program, file-local | zero |
| `malloc` | until `free` | garbage |

An uninitialized local is **undefined** (the `garbage.c` demo).

### Macros

```c
#define MAX(a, b) ((a) > (b) ? (a) : (b))
```

Arguments can be evaluated twice (`MAX(++i, j)` increments twice). Prefer an
inline function when side effects matter.

---

## 2. Functions, modules, Make

* Header (`heater.h`) declares the public interface; `.c` defines it.
* `static` at file scope hides a function/variable from other translation units.
* Compile separately, then link:

```sh
gcc -c main.c
gcc -c f.c
gcc -o program main.o f.o
```

A minimal `Makefile`:

```make
CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic

all: program
program: main.o f.o
	$(CC) $(CFLAGS) -o $@ $^
clean:
	rm -f program *.o
```

---

## 3. File I/O

### File descriptors

A file descriptor (fd) is a small non-negative `int` index into the process's
open-file table. `0 = stdin`, `1 = stdout`, `2 = stderr`
(`STDIN_FILENO`, `STDOUT_FILENO`, `STDERR_FILENO`).

Several fds can point to the same open file description (after `dup()` or
`fork()`), sharing the file offset and status flags.

### Core calls

```c
int open(const char *path, int flags, /* mode_t mode */);
ssize_t read(int fd, void *buf, size_t n);       // n bytes, 0 = EOF, -1 = error
ssize_t write(int fd, const void *buf, size_t n);
int close(int fd);
off_t lseek(int fd, off_t offset, int whence);   // SEEK_SET/CUR/END
```

| flag | meaning |
|------|---------|
| `O_RDONLY`, `O_WRONLY`, `O_RDWR` | access mode (exactly one) |
| `O_CREAT` | create if missing (needs `mode`) |
| `O_TRUNC` | truncate to length 0 |
| `O_APPEND` | atomic append on every `write` |
| `O_EXCL` | with `O_CREAT`: fail if it already exists |
| `O_NONBLOCK` | non-blocking I/O |

Modes: `S_IRUSR`, `S_IWUSR`, `S_IXUSR`, and group/other equivalents.
`S_IRUSR|S_IWUSR` = `rw-------`.

### Error handling

```c
int fd = open(path, O_RDONLY);
if (fd == -1) { perror("open"); return -1; }
```

`errno` is set only on failure; success does **not** clear it. `perror()` and
`strerror(errno)` turn it into text. Common values: `ENOENT`, `EACCES`, `EINTR`,
`ENOSPC`, `EBADF`, `EEXIST`.

### Read/write loop

```c
char buf[4096];
ssize_t r;
while ((r = read(src, buf, sizeof buf)) > 0) {
    ssize_t off = 0;
    while (off < r) {
        ssize_t w = write(dst, buf + off, r - off);
        if (w == -1) { perror("write"); return -1; }
        off += w;
    }
}
if (r == -1) { perror("read"); return -1; }
```

`read`/`write` may transfer fewer bytes than requested. For exam-sized tasks a
single `write` is usually accepted, but the loop is the correct pattern.

### Buffering

* `stdio` (`printf`, `fprintf`) buffers in user space. `fflush()` pushes to the
  kernel; `fsync()` pushes to disk.
* `_IOFBF` = full buffering, `_IOLBF` = line buffering, `_IONBF` = none.
* Syscalls (`read`/`write`) are unbuffered from the C library's point of view.

### Other file operations

`dup(fd)` duplicates an fd (same open file description, shared offset).
`truncate(path, len)` / `ftruncate(fd, len)` change size.
`mkdir`, `rename`, `remove` (`unlink`/`rmdir`), `mkstemp` for temp files.
`stat`/`fstat` return metadata (`struct stat`, `st_size`, `st_mode`).

---

## 4. Processes and signals

### Memory layout

```
high addresses
+------------------+
| stack            | grows down (frames)
+------------------+
|                  |
| shared libraries |
+------------------+
| heap             | grows up (malloc/brk)
+------------------+
| bss              | zero-initialized data
+------------------+
| data             | initialized data
+------------------+
| text             | code (read-only)
+------------------+
low addresses
```

`etext`, `edata`, `end` mark segment boundaries. `sbrk()`/`brk()` move the
program break (heap end). `malloc` is a library allocator on top of `sbrk`/`mmap`.

### Virtual memory

Each process has its own virtual address space. The kernel maps virtual pages to
physical frames via page tables. Accessing an unmapped page → `SIGSEGV`.
Processes are isolated; read-only text can be shared.

### `fork`

```c
pid_t pid = fork();
if (pid == 0) {
    /* child: pid == 0 */
} else if (pid > 0) {
    /* parent: pid == child's PID */
} else {
    /* error: -1 */
}
```

* The child gets a copy of the parent's address space (copy-on-write).
* Open file descriptors are duplicated and share the open file description
  (and therefore the file offset).
* Global variables are **separate copies** after `fork()`.
* The child does not automatically run first; scheduling is arbitrary.

### `exec`

`execv(path, argv)`, `execvp(file, argv)`, `execlp(file, arg0, ..., NULL)` replace
the process image. They return **only on error**. `argv` must be `NULL`-terminated.

```c
char *args[] = { "/bin/ls", "-l", NULL };
execv("/bin/ls", args);
perror("execv");
_exit(127);
```

### `wait`

```c
int status;
pid_t pid = wait(&status);       // blocks for one child
if (pid == -1) { /* ECHILD: no children left */ }
if (WIFEXITED(status))
    printf("exit=%d\n", WEXITSTATUS(status));
```

`wait(NULL)` ignores the status. To wait for all children:
`while (wait(NULL) > 0) {}`. A terminated child that is never waited for becomes
a **zombie**; an orphan is adopted by `init`/`systemd` (`getppid() == 1`).

### `exit` vs `_exit`

`exit(status)` runs `atexit` handlers and flushes stdio, then calls `_exit`.
`_exit(status)` terminates immediately (safe in a forked child after `exec` fails).
`return n` from `main` is equivalent to `exit(n)`.

### Environment

`extern char **environ;` is the environment array.
`getenv("NAME")`, `setenv("NAME", "value", overwrite)`,
`putenv("NAME=value")` (string must stay alive, often heap-allocated).

### Signals

Signals are asynchronous software interrupts. Common ones:

| signal | default | trigger |
|--------|---------|---------|
| `SIGINT` (2) | terminate | Ctrl-C |
| `SIGQUIT` (3) | core dump | Ctrl-\ |
| `SIGKILL` (9) | terminate | cannot be caught/ignored |
| `SIGSEGV` (11) | core dump | invalid memory access |
| `SIGPIPE` (13) | terminate | write to closed pipe/socket |
| `SIGALRM` (14) | terminate | `alarm()` timer |
| `SIGTERM` (15) | terminate | polite kill |
| `SIGCHLD` (17) | ignore | child stopped/terminated |
| `SIGTSTP` (20) | stop | Ctrl-Z |
| `SIGUSR1`/`SIGUSR2` | terminate | user-defined |

```c
volatile sig_atomic_t done = 0;
void handler(int sig) { done = 1; }

signal(SIGINT, handler);        // simple, old API
alarm(5);                       // SIGALRM in 5 s
pause();                        // sleep until a signal is handled
```

Better: `sigaction()` for portable semantics. A handler should do as little as
possible (set a flag, `write` to an fd, `sem_post`); `printf` is not
async-signal-safe. Use `volatile sig_atomic_t` for flags.

`kill(pid, sig)` sends a signal; `raise(sig)` sends to self.
`sigprocmask()` blocks/unblocks signals; `sigsuspend()` atomically unblocks and
waits. `sleep()` returns early if interrupted (remaining seconds > 0).

---

## 5. Threads and synchronization (lesson 6 — also in the final)

### Threads vs processes

All threads of a process share: global variables, heap, file descriptors,
signal handlers, PID, current directory. Each thread has its own stack, registers,
thread ID, `errno`, and signal mask.

`fork()` duplicates; `pthread_create()` shares.

### API

```c
void *start(void *arg);
pthread_t t;
pthread_create(&t, NULL, start, arg);   // start runs in new thread
pthread_join(t, &retval);               // wait, collect return value
pthread_detach(t);                      // no join; resources auto-freed
pthread_exit(retval);                   // end calling thread
```

* `pthread_create` returns 0 on success, an error number otherwise (not `-1`).
* `return` from the start routine == `pthread_exit(return_value)`.
* Returning from `main` terminates **all** threads.
* Pass/return data via `void *`; cast to the real type. Return a heap pointer if
  the value must outlive the thread.

### Race condition

```c
volatile int g = 0;
/* two threads: */ for (int i = 0; i < n; i++) g++;
```

`g++` is read-modify-write, not atomic. The final value can be less than `2*n`.
`volatile` does not make it atomic; it only prevents some compiler optimizations.

### Mutex

```c
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_lock(&m);     // blocking; deadlock if locked twice by same thread
/* critical section */
pthread_mutex_unlock(&m);
```

`pthread_mutex_trylock` returns `EBUSY` instead of blocking; `pthread_mutex_timedlock`
returns `ETIMEDOUT` after a timeout.

### Condition variables (producer/consumer)

```c
pthread_cond_t not_full  = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
int stock = 0;

/* producer */                    /* consumer */
lock(&m);                         lock(&m);
while (stock == MAX)              while (stock == 0)
    wait(&not_full, &m);              wait(&not_empty, &m);
stock++;                          stock--;
signal(&not_empty);               signal(&not_full);
unlock(&m);                       unlock(&m);
```

* Always `while`, not `if` (spurious wake-ups).
* `pthread_cond_wait` atomically releases the mutex and reacquires it on wake-up.
* Signal the *other* condition. `broadcast` wakes all waiters.

---

## 6. Assessment I style (what to expect from the format)

* Multiple-response questions: +1 for a correct mark, −1 for a wrong mark,
  no mark = 0; a question never scores below 0. If unsure, leave blank.
* Open questions: correctness, completeness, brevity.
* Programming tasks: idea/sketch **and** implementation.
* Signatures are usually given; includes and most error handling are omitted.
* Write short, correct C, not production code.

---

## Self-check

1. Why does `sizeof(size_t) == sizeof(long)` on Linux but not necessarily elsewhere?
2. What does `read()` return at EOF? What does `write()` return on a closed pipe?
3. Explain the difference between `exit()` and `_exit()`.
4. After `fork()`, are global variables shared? After `pthread_create()`?
5. Why is `while (cond) pthread_cond_wait(...)` preferred over `if`?
6. What is a zombie, and how do you avoid one?
