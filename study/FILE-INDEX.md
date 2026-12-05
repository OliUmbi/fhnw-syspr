# Repository file index

Every source file in the repo, with a one-line description. The detailed notes
are in the module documents; this is the “what is in this folder?” map.

---

## `00/` — Introduction

| File | What it is |
|------|------------|
| `hello.c` | minimal `printf("Hello World\n")` |
| `size.c` | prints `sizeof` of the basic types |
| `Syspr00Einfuehrung.pdf` | lecture slides |

## `01/` — First steps in C

| File | What it shows |
|------|---------------|
| `hello.c` | minimal program |
| `basics.c` | constants, variables, assignment, expression |
| `expr.c` | precedence, integer/float conversion |
| `sizeof.c` | `sizeof` of integer and floating types |
| `limits.c` | `CHAR_MIN`/`MAX`, `INT_MIN`/`MAX`, etc. |
| `bits.c` | printing the bits of an integer |
| `boolean.c` | `_Bool`, truth values |
| `odd.c` | `scanf`, `%` even/odd |
| `upper.c` | ASCII case conversion |
| `switch.c` | `switch`/`case`/`break`/`default` |
| `do_while.c` | `do { } while` input loop |
| `strings.c` | string as `char *`, NUL termination |
| `arrays.c` | array initialization and length |
| `arr_ptr.c` | array/pointer arithmetic |
| `pointers.c` | `&`, `*`, printing a pointer |
| `structs.c` | `struct point`, member access |
| `typedef.c` | `typedef` structs, nested structs |
| `unions.c` | union + bit-fields, endianness |
| `variants.c` | union with `int`/`float` |
| `tree.c` | tree nodes on the stack |
| `tree_v2.c` | tree nodes on the heap, `free` leaves-first |
| `tree_v3.c` | tree with `char label[32]` + `strcpy` |
| `quine.c` | program that prints its own source |
| `args.c` | `argc`/`argv`, validating and printing args |
| `makefile` | builds all lesson-1 examples |
| `Syspr01ErsteSchritteInC.pdf` | lecture slides |

## `02/` — Functions

| File | What it shows |
|------|---------------|
| `f.c` / `main.c` | separate compilation, `main` calls `f` |
| `makefile` | object files, linking, `nest/home` |
| `power.c` | function with loop |
| `fib.c` | recursive Fibonacci |
| `map.c` | function pointer (`int (*f)(int)`) |
| `max.c` | macro vs function, double evaluation |
| `swap.c` | pass by reference (`int *`) |
| `struct.c` | returning a struct by value |
| `struct_v2.c` | returning a heap-allocated struct |
| `count.c` | global counter |
| `static.c` | `static` local keeps state |
| `scope.c` | global/local/block scope |
| `garbage.c` | uninitialized local is garbage |
| `atoi.c` | `atoi` |
| `errno.c` | `errno`, `perror`, `strerror` |
| `error.c` | `open` error and `errno` |
| `sys_t.c` | `pid_t` from `<sys/types.h>` |
| `version.c` | glibc version macros |
| `heater/heater.c` | module implementation, `static` state/helpers |
| `heater/heater.h` | public interface and constants |
| `heater/home.c` | user of the heater module |
| `heater/makefile` | builds `home` from two `.c` files |
| `swap.pdf` | exercise sheet |
| `Syspr02Funktionen.pdf` | lecture slides |

## `03/` — File I/O

| File | What it shows |
|------|---------------|
| `open.c` | `open`/`close`, `perror` |
| `read.c` | read loop until EOF, `assert(r == 0)` |
| `write.c` | `open(O_CREAT)`, `write`, `strlen` |
| `append.c` | `lseek(SEEK_END)` + `write` (not atomic) |
| `append_v2.c` | `O_APPEND` (atomic append) |
| `lseek.c` | `SEEK_SET`/`CUR`/`END`, file size |
| `dup.c` | `dup`, shared offset, two open descriptions |
| `truncate.c` | `ftruncate` to a shorter length |
| `stdio_buf.c` | `setvbuf`, stdio buffering |
| `tmp_file.c` | `mkstemp`, `unlink` |
| `dir.c` | `mkdir`, `rename`, `remove` |
| `cpu_temp.c` | sysfs temperature file → CSV, `lseek`, `sleep` |
| `makefile` | builds the lesson-3 examples |
| `Syspr03FileIO.pdf` | lecture slides |

## `04/` — Processes and signals

| File | What it shows |
|------|---------------|
| `pid.c` | `getpid`, `getppid` |
| `segments.c` | `etext`/`edata`/`end`, text/data/bss/stack |
| `break.c` | `sbrk(0)`, `brk` |
| `malloc.c` | naive `malloc`/`free` with `sbrk`/`brk` |
| `malloc_v2.c` | block list, first fit, reuse |
| `impl.c` | allocator metadata before the pointer |
| `size.c` | `malloc` usable size / metadata |
| `environ.c` | `environ`, `getenv`, `setenv`, `putenv` |
| `sigint.c` | `signal(SIGINT, ...)`, handler (unsafe `printf`) |
| `pause.c` | handler sets a `volatile` flag, `pause` |
| `makefile` | builds the lesson-4 examples |
| `sigint.png` | signal illustration |
| `Syspr04ProzesseUndSignale.pdf` | lecture slides |

## `05/` — Process lifecycle

| File | What it shows |
|------|---------------|
| `fork.c` | `fork`, child/parent, `wait` |
| `fffork.c` | three forks, exponential process count |
| `exec.c` | `fork` + `execve`, code after `exec` not run |
| `execlp.c` | `execlp("curl", ...)`, `wait` |
| `hello.c` | tiny program executed by `exec` |
| `sync.c` | parent/child synchronization with `SIGUSR1` + `sigsuspend` |
| `bye/abort.c` | `abort()` |
| `bye/assert.c` | failing `assert` |
| `bye/kill.c` | `kill(getpid(), SIGABRT)` |
| `bye/null.c` | NULL dereference → `SIGSEGV` |
| `bye/recursive.c` | infinite recursion → stack overflow |
| `bye/trap.c` | division by zero → `SIGFPE` |
| `makefile` | builds the lesson-5 examples |
| `Syspr05ProzessLebenszyklus.pdf` | lecture slides |

## `06/` — Threads and synchronization

| File | What it shows |
|------|---------------|
| `thread.c` | `pthread_create`, `pthread_join` |
| `thread_arg.c` | argument/return value via `void *` |
| `iter.c` | two threads, unsynchronized `g++` race |
| `iter_mutex.c` | mutex-protected increment |
| `prod.c` | producer/consumer with a mutex (busy polling) |
| `prod_cond.c` | producer/consumer with condition variables |
| `eintr.c` | `errno` and `EINTR` |
| `errno.sh` | shell script showing the `errno` macro expansion |
| `makefile` | builds with `-pthread` |
| `Syspr06ThreadsUndSynchronisation.pdf` | lecture slides |

## `07/` — Assessment I

| File | Content |
|------|---------|
| `README.md` | links to public Assessment I papers (FS26, HS25, …) |

## `08/` — IPC with pipes

| File | What it shows |
|------|---------------|
| `pipe.c` | child writes `"hello"`, parent reads |
| `fifo_w.c` | FIFO writer |
| `fifo_r.c` | `mkfifo`, FIFO reader, `remove` |
| `README.md` | TLPI examples + links |
| `Syspr08IPCMitPipes.pdf` | lecture slides |

## `09/` — Sockets

| File | What it shows |
|------|---------------|
| `http_client.c` | HTTP GET over TCP, read response until EOF |
| `http_server.c` | HTTP server, request header state machine, fixed response |
| `README.md` | TLPI UNIX/Internet socket examples + links |
| `Syspr09Sockets.pdf` | lecture slides |

## `10/` — POSIX IPC

| File | Content |
|------|---------|
| `README.md` | TLPI `pmsg_*`, `psem_*`, `pshm_*` links |
| `Syspr10PosixIPC.pdf` | lecture slides |

The in-class message-queue/semaphore/shared-memory examples are in
[`examples/`](examples/).

## `11/` — Time

| File | What it shows |
|------|---------------|
| `time.c` | time an `execvp` child with `times()`, `tms_cutime`/`cstime` |
| `locale.c` | `setlocale`, `%'` thousands separator |
| `README.md` | TLPI time examples + links |
| `Syspr11Zeitmessung.pdf` | lecture slides |

## `12/` — Terminals

| File | What it shows |
|------|---------------|
| `color.c` | ncurses colors, `init_pair`, `COLOR_PAIR` |
| `curses.c` | ncurses drawing, `cbreak`, `noecho`, `getch` |
| `psax.c` | curses `ps ax` viewer, `popen`, `kill` |
| `tty_id.c` | `isatty`, `ttyname` |
| `README.md` | TLPI terminal examples + links |
| `Syspr12Terminals.pdf` | lecture slides |

## `13/` — Assessment II

| File | Content |
|------|---------|
| `README.md` | links to public Assessment II papers (FS26, HS25, …) |

## `14/` — Further kinds of I/O

| File | What it shows |
|------|---------------|
| `blink.c` | wiringPi GPIO output, LED blink |
| `gps.c` | wiringPi serial, read NMEA from a GPS |
| `README.md` | slides + links |
| `Syspr14WeitereArtenVonIO.pdf` | lecture slides |

## `kilo/`

| File | What it is |
|------|------------|
| `kilo.c` | the `kilo` text editor (terminals lesson case study) |
| `Makefile` | builds `kilo` |
