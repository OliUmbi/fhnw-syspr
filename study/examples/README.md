# In-class examples

These are the teacher's in-class code examples (as posted in the course), lightly
formatted so they compile on Linux. They match the module notes:

* `08_*` — pipes, EOF synchronization, pipeline, FIFO demo
* `09_*` — UNIX/Internet stream sockets, HTTP
* `10_*` — POSIX message queues, semaphores, shared memory
* `11_*` — calendar time, `struct tm`, `mktime`, `strftime`, `times`, `alarm`

The prose notes explain the details; these files are for running and re-typing.

## Build

```sh
make            # builds all examples with the right flags
make clean
```

Or compile one file at a time:

```sh
# pipes / sockets
gcc -std=c99 -Wall -Wextra 08_pipe.c -o 08_pipe

# threads / semaphores
gcc -std=c99 -Wall -Wextra -pthread 10_sem.c -o 10_sem

# POSIX mq / shm (older glibc)
gcc -std=c99 -Wall -Wextra 10_mq_open.c -o 10_mq_open -lrt

# curses
gcc 12_color.c -o 12_color -lncurses
```

## Run notes

| program | how to run |
|---------|------------|
| `08_pipe` | `./08_pipe` |
| `08_sync` | `./08_sync` (takes ~2 s) |
| `08_shell` | `./08_shell` (runs `ls \| wc -l`) |
| `09_stream_server_un` | `./09_stream_server_un` then `./09_stream_client_un` in another shell |
| `09_stream_server_in` | `./09_stream_server_in` then `./09_http_client_in` |
| `10_mq_open` | `./10_mq_open` once, then sends/receives |
| `10_mq_send` | `./10_mq_send hello 0` |
| `10_mq_recv` | `./10_mq_recv` |
| `10_sem` | `./10_sem 10 3` (10 cars, 3 slots) |
| `10_parking` | `./10_parking 3`, then `./10_car` in other shells |
| `10_shmw` / `10_shmr` | `./10_shmw`, then `./10_shmr`, then `shm_unlink` via a small program or `rm /dev/shm/shm` |
| `11_time` | `./11_time` |
| `11_tm` / `11_mk` / `11_strf` | `./11_tm`, `./11_mk`, `./11_strf` |
| `11_times` | `./11_times 320000000` |
| `11_alarm` | `./11_alarm` (prints after 1 s) |

## Known quirks (deliberately kept as teaching points)

* `08_pipe.c`: the repo version writes the terminating `'\0'`; the in-class
  version writes exactly 5 bytes. Both are shown in the notes.
* `09_stream_server_skeleton.c`: `addr`/`addr_len` are uninitialized — it only
  shows the call order. Use the `_un` version for a working server.
* `09_stream_server_un.c`: `unlink()` the path before `bind()` on a second run.
* `10_mq_open.c`: zero the `struct mq_attr` first; the teacher's version sets only
  two fields (the others are ignored by `mq_open`, but zeroing is cleaner).
* `10_mq_recv.c`: `mq_receive` takes `unsigned int *` for the priority.
* `10_sem.c`, `10_semproc.c`, `10_car.c`: use `random()`, which needs
  `_DEFAULT_SOURCE` under strict `-std=c99`; the files define it.
* `10_shmw.c`: `ftruncate()` needs `_XOPEN_SOURCE 500` under strict C99; the file
  defines it.
* `10_sem.c`, `10_semproc.c`: run forever; stop with Ctrl-C. With more cars than
  slots, Linux `sem_getvalue()` prints 0 while waiters exist.
* `11_time.c`: `ctime()` returns a static buffer; two calls may overwrite each
  other. Print/copy immediately.
* `11_alarm.c`: a signal arriving between `alarm(1)` and `pause()` would hang;
  the robust version blocks `SIGALRM` and uses `sigsuspend()`.
