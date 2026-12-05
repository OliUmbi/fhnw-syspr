# Lesson 11 — Time Measurement

**Goal:** represent calendar time and CPU time, convert between formats, measure
real vs. process time, and use timers/sleep.

---

## 1. Two kinds of time

| kind | meaning | good for |
|------|---------|----------|
| **real time** (wall clock) | calendar time / elapsed time | timestamps, timeouts, periodic actions |
| **process time** (CPU time) | CPU seconds consumed by a process | performance, algorithm comparison |

Real time includes waiting (sleep, I/O, scheduling). CPU time is split into:

* **user time** — code running in user mode,
* **system time** — kernel work on behalf of the process (syscalls, paging).

`real >= user + sys` in general; with multiple threads/cores, `user + sys` can
exceed real time.

---

## 2. Calendar time

### Epoch

UNIX time is seconds since **1970-01-01 00:00:00 UTC** (the epoch), ignoring
leap seconds. `time_t` is signed; on 32-bit systems it overflows in 2038.

```c
time_t t = time(NULL);     // seconds since epoch, or (time_t) -1
```

### Formats

| type | content |
|------|---------|
| `time_t` | integer seconds since epoch |
| `struct tm` | broken-down calendar fields |
| `struct timeval` | `tv_sec`, `tv_usec` (microseconds) |
| `struct timespec` | `tv_sec`, `tv_nsec` (nanoseconds) |
| `clock_t` | clock ticks (CPU time) |

```c
struct tm {
    int tm_sec;    // 0..60 (leap second)
    int tm_min;    // 0..59
    int tm_hour;   // 0..23
    int tm_mday;   // 1..31
    int tm_mon;    // 0..11   (!) January = 0
    int tm_year;   // years since 1900 (!)
    int tm_wday;   // 0..6, Sunday = 0
    int tm_yday;   // 0..365, Jan 1 = 0
    int tm_isdst;  // >0 DST, 0 no DST, <0 unknown
};
```

Gotchas: `tm_mon` is 0-based, `tm_year` is relative to 1900.

### Conversion functions

```
time_t ──ctime──► string (local, static buffer)
time_t ──gmtime──► struct tm (UTC, static buffer)
time_t ──localtime──► struct tm (local, static buffer)
struct tm ──mktime──► time_t (normalizes fields)
struct tm ──asctime──► string (static buffer)
struct tm ──strftime──► formatted string
string ──strptime──► struct tm
```

```c
char *ctime(const time_t *t);            // "Wed Jun  8 14:22:34 2011\n"
struct tm *gmtime(const time_t *t);      // UTC
struct tm *localtime(const time_t *t);   // local time zone
time_t mktime(struct tm *tm);            // local tm -> time_t
char *asctime(const struct tm *tm);      // tm -> string
size_t strftime(char *s, size_t max, const char *fmt, const struct tm *tm);
char *strptime(const char *s, const char *fmt, struct tm *tm);
```

### Static-buffer trap (very exam-relevant)

`ctime`, `asctime`, `gmtime` and `localtime` return pointers to **static**
storage that is reused by the next call. This is not thread-safe.

```c
time_t t1 = time(NULL);
char *s1 = ctime(&t1);
sleep(1);
time_t t2 = time(NULL);
char *s2 = ctime(&t2);
printf("%s", s1);   // may already show t2!
printf("%s", s2);
```

Both `s1` and `s2` may point to the same buffer. Print/copy immediately, or use
`ctime_r`, `gmtime_r`, `localtime_r`, `asctime_r`.

`ctime` and `asctime` append a `'\n'`; the string is 26 bytes including `'\0'`.

### `mktime` normalization

```c
struct tm *tm = localtime(&t);
tm->tm_min += 180;      // add 3 hours
mktime(tm);             // normalizes min/hour/mday/... and fills wday/yday
printf("%d:%d:%d\n", tm->tm_hour, tm->tm_min, tm->tm_sec);
```

Values outside their normal range are carried into the next field. Set
`tm_isdst = -1` before `mktime` if you want the system to decide DST.

### `strftime` formats

| spec | meaning | example |
|------|---------|---------|
| `%Y` | year 4 digits | 2026 |
| `%m` | month 01–12 | 12 |
| `%d` | day 01–31 | 05 |
| `%H` | hour 00–23 | 14 |
| `%M` | minute 00–59 | 22 |
| `%S` | second 00–60 | 34 |
| `%F` | `%Y-%m-%d` | 2026-12-05 |
| `%T` | `%H:%M:%S` | 14:22:34 |
| `%a` | abbreviated weekday | Sat |
| `%b` | abbreviated month | Dec |
| `%Z` | time zone name | CET |
| `%z` | offset | +0100 |
| `%%` | literal `%` | % |

ISO 8601 UTC example:

```c
char s[32];
struct tm *tm = gmtime(&t);
size_t w = strftime(s, sizeof s, "%Y-%m-%dT%H:%M:%SZ", tm);
if (w == 0) { /* buffer too small */ }
```

The trailing `Z` means UTC — use `gmtime`, not `localtime`.

`strptime` is the inverse; `memset` the `struct tm` first, and check for `NULL`.

### Time zones and locale

* `TZ` environment variable, e.g. `TZ=':US/Hawaii'` or `TZ=':UTC'`.
* `tzset()` reads `TZ` and sets `tzname[2]`, `timezone`, `daylight`.
* `setlocale(LC_ALL, "de_CH.UTF-8")` affects number/date formatting (`%c`, `%x`,
  thousands separator `%'d`).

```c
setlocale(LC_ALL, "de_CH.UTF-8");
printf("%'.2Lf\n", 10000.5);   // 10'000.50 (long double + thousands separator)
```

---

## 3. Process (CPU) time

### `times()`

```c
#include <sys/times.h>
clock_t times(struct tms *buf);

struct tms {
    clock_t tms_utime;   // user time of this process
    clock_t tms_stime;   // system time of this process
    clock_t tms_cutime;  // user time of terminated children
    clock_t tms_cstime;  // system time of terminated children
};
```

* Return value: clock ticks since an arbitrary fixed point. **Only differences
  are meaningful.**
* Ticks per second: `sysconf(_SC_CLK_TCK)` (usually 100).
* Children's times are included only after they have been `wait()`ed for.

```c
struct tms t0, t1;
clock_t c0 = times(&t0);
/* work */
clock_t c1 = times(&t1);
long tps = sysconf(_SC_CLK_TCK);
printf("real %f\n", (double)(c1 - c0) / tps);
printf("user %f\n", (double)(t1.tms_utime - t0.tms_utime) / tps);
printf("sys  %f\n", (double)(t1.tms_stime - t0.tms_stime) / tps);
```

### `clock()`

```c
clock_t clock(void);          // CPU time, CLOCKS_PER_SEC ticks/s
```

On Linux it measures only the process (not children). Different resolution from
`times()`; don't mix `CLOCKS_PER_SEC` and `_SC_CLK_TCK`.

### Wall-clock variants

```c
int gettimeofday(struct timeval *tv, struct timezone *tz);   // tz obsolete, NULL
int clock_gettime(clockid_t id, struct timespec *tp);
```

| clock id | meaning |
|----------|---------|
| `CLOCK_REALTIME` | wall clock, can jump (NTP/settimeofday) |
| `CLOCK_MONOTONIC` | steadily increasing, not affected by clock changes |
| `CLOCK_PROCESS_CPUTIME_ID` | CPU time of this process |
| `CLOCK_THREAD_CPUTIME_ID` | CPU time of this thread |

Use `CLOCK_MONOTONIC` for measuring elapsed intervals.

---

## 4. Timers and sleeping

```c
unsigned int alarm(unsigned int seconds);   // SIGALRM after seconds; 0 cancels
unsigned int sleep(unsigned int seconds);   // returns remaining seconds if interrupted
int pause(void);                            // block until a signal is handled
int nanosleep(const struct timespec *req, struct timespec *rem);
```

`alarm` is one-shot. `sleep` may return early when a signal arrives; loop if you
need the full duration: `while (sleep(10) > 0) {}`.

Interval timers:

```c
int setitimer(int which, const struct itimerval *new, struct itimerval *old);
int getitimer(int which, struct itimerval *cur);

struct itimerval {
    struct timeval it_interval;   // period; {0,0} = one-shot
    struct timeval it_value;      // time until first signal
};
```

| `which` | signal |
|---------|--------|
| `ITIMER_REAL` | `SIGALRM` (wall clock) |
| `ITIMER_VIRTUAL` | `SIGVTALRM` (user CPU) |
| `ITIMER_PROF` | `SIGPROF` (user + system CPU) |

Timers do not drift: the next signal is scheduled relative to the previous
expiry, not to when the process actually runs.

### The teacher's alarm example

```c
#include <stdio.h>
#include <signal.h>
#include <unistd.h>

void handle(int sig) {}

int main(void) {
    signal(SIGALRM, handle);
    alarm(1);
    pause();
    printf("alarm!\n");
    return 0;
}
```

`pause()` blocks until `SIGALRM` is delivered; the handler returns, `pause`
returns `-1`/`EINTR`, and the program continues. Subtle race: if the signal
arrives between `alarm(1)` and `pause()`, `pause()` waits forever. The robust
pattern blocks `SIGALRM`, arms the timer, then `sigsuspend()`s.

---

## 5. The teacher's examples, annotated

### `time.c` — two timestamps

```c
time_t t = time(NULL);
char *s = ctime(&t);
sleep(1);
time_t t2 = time(NULL);
char *s2 = ctime(&t2);
printf("%ld, %s", t, s);
printf("%ld, %s", t2, s2);
```

The `time_t` values are correct, but `s` and `s2` may alias the same static
buffer, so the first line can show the second timestamp. Copy the string or print
immediately.

### `tm.c` — UTC vs local

```c
struct tm *tm_utc = gmtime(&t);
printf("%s", asctime(tm_utc));
struct tm *tm_loc = localtime(&t);
printf("%s", asctime(tm_loc));
printf("%d:%d:%d\n", tm_loc->tm_hour, tm_loc->tm_min, tm_loc->tm_sec);
```

Works because each result is consumed before the next call. Don't keep `tm_utc`
across `localtime`.

### `mk.c` — `mktime` normalization

```c
tm_loc->tm_min += 180;
mktime(tm_loc);
printf("%d:%d:%d\n", tm_loc->tm_hour, tm_loc->tm_min, tm_loc->tm_sec);
```

Adds 3 hours and normalizes hour/day.

### `strf.c` — ISO 8601

```c
char *format = "%Y-%m-%dT%H:%M:%SZ";
int len = strlen("2023-05-23T11:14:00Z") + 1;
char s[len];
size_t w = strftime(s, len, format, tm_utc);
assert(s[w] == '\0');
printf("%s\n", s);
```

Always reserve the terminating `'\0'` and check the return value.

### `times.c` — real/user/sys

```c
struct tms t0, t1;
clock_t c0 = times(&t0);
/* busy work */
clock_t c1 = times(&t1);
long tps = sysconf(_SC_CLK_TCK);
printf("real: %lf\nuser: %lf\nsys: %lf\n",
       1.0 * (c1 - c0) / tps,
       1.0 * (t1.tms_utime - t0.tms_utime) / tps,
       1.0 * (t1.tms_stime - t0.tms_stime) / tps);
```

### `11/time.c` (repo) — time a child program

```c
struct tms t0_buf;
clock_t t0 = times(&t0_buf);
pid_t pid = fork();
if (pid == 0) {
    execvp(argv[1], argv + 1);      // does not return
}
fflush(stdout);                     // before fork/wait: avoid duplicate output
wait(NULL);
struct tms t1_buf;
clock_t t1 = times(&t1_buf);

long ticks_per_s = sysconf(_SC_CLK_TCK);
printf("\nreal \t%ld\nuser \t%lfs\nsys \t%lfs\n",
       (t1 - t0) / ticks_per_s,
       (t1_buf.tms_cutime - t0_buf.tms_cutime) / (double) ticks_per_s,
       (t1_buf.tms_cstime - t0_buf.tms_cstime) / (double) ticks_per_s);
```

Key points:

* Flush stdio before forking (or at least before waiting) so buffered output is
  not duplicated or reordered; this example flushes in the parent after `fork()`.
  The child `exec`s immediately, which discards the inherited stdio buffers.
* Child CPU time appears in `tms_cutime`/`tms_cstime` only after `wait()`.
* Real time is wall-clock ticks between the two `times()` calls.

### `locale.c`

```c
char *c = setlocale(LC_ALL, argv[1]);
if (c == NULL) { printf("error"); return -1; }
printf("%'.2Lf\n", 10000.5);
```

`%'` enables the locale's thousands separator; `%Lf` is for `long double`.

---

## 6. The "tomorrow 00:00:00" pattern (past final)

```c
time_t now = time(NULL);
struct tm *tm = localtime(&now);   // copy if you need it later
tm->tm_mday += 1;                  // tomorrow
tm->tm_hour = 0;
tm->tm_min  = 0;
tm->tm_sec  = 0;
tm->tm_isdst = -1;                 // let mktime decide DST
time_t tomorrow = mktime(tm);      // normalizes the date
printf("%s", ctime(&tomorrow));    // default OS format, includes '\n'
```

Alternatively `printf("%s", asctime(tm))` after `mktime(tm)`. `ctime`/`asctime`
produce exactly the `date`-style format (`Wed Jun  5 00:00:00 2024`).

---

## 7. Why `a`, `b`, `c` differ (past final)

| program | real | user | sys | reason |
|---------|------|------|-----|--------|
| `sleep(3)` | ~3 s | ~0 | ~0 | process is blocked, no CPU |
| `while (n--) {}` | ~3 s | ~3 s | ~0 | pure user-mode computation |
| `while (time(NULL)-t0 < 3) {}` | ~3 s | ~1 s | ~2 s | tight loop of syscalls (kernel time) |

This is the classic real vs. user vs. system explanation.

---

## Self-check

1. What is the epoch, and what does `time_t` count?
2. Why is `tm_mon` 0-based and `tm_year` relative to 1900?
3. Why are `ctime`/`localtime` results dangerous to store?
4. What does `mktime` do with out-of-range fields? What about `tm_isdst`?
5. Which format produces ISO 8601 UTC, and why `gmtime`?
6. What is the difference between real, user, and sys time?
7. Why are only `times()` **differences** meaningful?
8. What does `sleep` return when interrupted, and how do you sleep the full time?
9. Why can `alarm(1); pause();` hang?
