# syspr — Study Pack

Learning material for **System-Programmierung (syspr)** at FHNW, based on
[`tamberg/fhnw-syspr`](https://github.com/tamberg/fhnw-syspr/tree/master).

The **Assessment II** (final) focuses on **lessons 8–12**, but threads (lesson 6)
and the foundations from Assessment I still appear. This pack therefore has:

* a compact recap of lessons 0–7,
* a deep dive into lessons 8–12 and 14,
* annotated versions of the teacher's in-class examples,
* an exam guide with the exact style of the final and model solutions.

> The personal midterm PDF/result is **not** part of this repository.

---

## Repository map

| Folder | Content |
|--------|---------|
| `00/`–`06/` | lesson code: C basics, functions, file I/O, processes/signals, lifecycle, threads |
| `07/` | links to public Assessment I papers |
| `08/` | pipe and FIFO code |
| `09/` | HTTP client/server code |
| `10/` | no local code; the POSIX IPC examples are the in-class ones in [`examples/`](examples/) |
| `11/` | `time.c`, `locale.c` |
| `12/` | `color.c`, `curses.c`, `psax.c`, `tty_id.c` |
| `13/` | links to public Assessment II papers |
| `14/` | `blink.c`, `gps.c` |
| `kilo/` | the `kilo` text editor source used in the terminals lesson |

The lecture PDFs (`SysprNN*.pdf`) are in each module folder; they are the
primary source for the wording and diagrams. The notes here summarize them and
the code.

---

## Files

| File | Content |
|------|---------|
| [`SUMMARY.md`](SUMMARY.md) | One-file condensed revision sheet (base for the later A4 cheatsheet) |
| [`FILE-INDEX.md`](FILE-INDEX.md) | Every file in the repo with a one-line description |
| [`00-07-foundations.md`](00-07-foundations.md) | C, files, processes, signals, threads — the Assessment I recap |
| [`08-pipes.md`](08-pipes.md) | `pipe()`, `fork()`, EOF sync, `dup2()` pipelines, FIFOs |
| [`09-sockets.md`](09-sockets.md) | UNIX/Internet sockets, TCP/UDP, HTTP client/server |
| [`10-posix-ipc.md`](10-posix-ipc.md) | POSIX message queues, semaphores, shared memory |
| [`11-time.md`](11-time.md) | `time_t`, `struct tm`, `strftime`, `times()`, timers |
| [`12-terminals.md`](12-terminals.md) | termios, canonical/raw mode, ncurses, PTYs |
| [`14-embedded-io.md`](14-embedded-io.md) | GPIO, UART, Raspberry Pi (overview) |
| [`assessment-2-guide.md`](assessment-2-guide.md) | Exam format, likely tasks, model solutions, checklist |
| [`examples/`](examples/README.md) | The teacher's in-class code, cleaned up and annotated |
| [`index.html`](index.html) | Self-contained summary page (open in a browser) |

> The existing `../cheatsheet.md` in the repository root is the **Assessment I**
> sheet. The compressed **Assessment II / 08–14** sheet is intentionally not
> created yet; see `assessment-2-guide.md` §9 for the planned layout.

## Intentionally not covered

* `my/` — your personal scratch code; not part of the module material.
* `../cheatsheet.md` — the Assessment I sheet; left untouched.
* TLPI programs linked from the module READMEs but not vendored in this repo
  (e.g. `simple_pipe.c`, `us_xfr_sv.c`, `pshm_write.c`); the notes cover the same
  patterns and the in-class versions.
* The **Assessment II A4 cheatsheet** — intentionally deferred; see
  `assessment-2-guide.md` §9.
* The personal exam PDF/result — deliberately not part of the repository.

## Suggested study order

1. Read the module note and run the matching example.
2. Re-type the model solution from memory (the exam is handwritten code).
3. Explain the system interaction out loud: *who blocks, who wakes up, what does
   the kernel copy, what happens on `close()`?*
4. Do the self-check questions at the end of each module.
5. Finish with `assessment-2-guide.md`.

## Build environment

The code targets **Linux/POSIX** (the module uses a Raspberry Pi, WSL or a Linux VM).
On Windows, use WSL. Typical commands:

```sh
gcc -std=c99 -Wall -Wextra -Werror -pedantic file.c -o file
gcc -pthread file.c -o file            # threads
gcc file.c -o file -lrt                # mq_*, shm_* on older glibc
gcc file.c -o file -lncurses           # curses
gcc file.c -o file -lwiringPi          # Raspberry Pi GPIO/UART
```

Some examples need feature-test macros:

| Macro | Needed for |
|-------|------------|
| `_DEFAULT_SOURCE` | `sbrk()`, `brk()`, `setenv()`, `putenv()`, `random()` |
| `_XOPEN_SOURCE 500` | `mkstemp()`, `strdup()`, `ftruncate()`, `shm_open()` in strict C99 |
| `_GNU_SOURCE` | `pthread_setname_np()`, `gettid()`, misc GNU extensions |

## The one-sentence exam rule

For every programming task write **one short "Idee" (idea) sentence first**, then
the code. The teacher awards points for the idea/sketch *and* the implementation.
