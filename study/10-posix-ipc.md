# Lesson 10 — POSIX IPC: Message Queues, Semaphores, Shared Memory

**Goal:** use the three POSIX IPC mechanisms that go beyond pipes/sockets:
message queues (message-based transfer), semaphores (synchronization), and shared
memory (fast data sharing).

> The course covers **POSIX** IPC, not the older System V IPC (`msgget`, `semget`,
> `shmget`). Don't mix the two in the exam.

---

## 1. POSIX names

Message queues, named semaphores and shared memory use POSIX names:

* start with `/`,
* no other `/` inside,
* e.g. `/mq`, `/sem`, `/shm`, `/my_queue`.

They live in virtual file systems:

| object | Linux location |
|--------|----------------|
| message queue | `/dev/mqueue/<name>` (after mounting `mqueue`) |
| named semaphore | `/dev/shm/sem.<name>` |
| shared memory | `/dev/shm/<name>` |

Objects persist until `*_unlink()` (and, for some, until the last user closes).
This is why a failing `mq_open`/`sem_open`/`shm_open` is often a leftover object:
clean up with the matching `unlink`.

---

## 2. POSIX message queues

A message queue is a kernel-managed FIFO of **whole messages**, each with a
priority. Reading is message-based: one `mq_receive` returns exactly one message;
you cannot read half a message.

### API

```c
mqd_t mq_open(const char *name, int oflag, mode_t mode, struct mq_attr *attr);
int    mq_send(mqd_t mqd, const char *msg, size_t len, unsigned int prio);
ssize_t mq_receive(mqd_t mqd, char *msg, size_t len, unsigned int *prio);
int    mq_getattr(mqd_t mqd, struct mq_attr *attr);
int    mq_setattr(mqd_t mqd, const struct mq_attr *new, struct mq_attr *old);
int    mq_close(mqd_t mqd);
int    mq_unlink(const char *name);
```

`mqd_t` is the handle (message queue descriptor). `oflag` must contain exactly
one of `O_RDONLY`, `O_WRONLY`, `O_RDWR`, optionally OR-ed with `O_CREAT`,
`O_EXCL`, `O_NONBLOCK`, `O_CLOEXEC`.

`mode` and `attr` are required only with `O_CREAT`; otherwise pass `0`/`NULL`.

### Attributes

```c
struct mq_attr {
    long mq_flags;    // 0 or O_NONBLOCK (ignored by mq_open)
    long mq_maxmsg;   // max number of messages
    long mq_msgsize;  // max bytes per message
    long mq_curmsgs;  // current number of messages (read-only)
};
```

When creating, only `mq_maxmsg` and `mq_msgsize` are used. Zero the struct first:

```c
struct mq_attr attr = {0};
attr.mq_maxmsg  = 3;
attr.mq_msgsize = 1024;
mqd_t mqd = mq_open("/mq", O_RDWR | O_CREAT, S_IRUSR | S_IWUSR, &attr);
```

Limits on Linux: `msg_max` (default 10) for `mq_maxmsg`, `msgsize_max`
(default 8192) for `mq_msgsize`; see `/proc/sys/fs/mqueue/`.

### Semantics

* `mq_send` blocks if the queue is full (unless `O_NONBLOCK` → `EAGAIN`).
* `mq_receive` blocks if the queue is empty (unless `O_NONBLOCK` → `EAGAIN`).
* **Priority:** a higher `prio` is delivered first. Equal priorities are FIFO.
* `len` in `mq_send` must be ≤ `mq_msgsize` (`EMSGSIZE`).
* `mq_receive` needs a buffer of at least `mq_msgsize`; use `mq_getattr` to get it.
* Messages are **not** NUL-terminated; use the returned byte count.
* `mq_close` releases the descriptor but does not delete the queue.
* `mq_unlink` removes the name; the object is destroyed when no descriptors remain.

### The teacher's examples

**Create** (`mq_open.c`):

```c
char *mq_name = "/mq";
mq_unlink(mq_name);                 // remove old queue

struct mq_attr attr = {0};          // zero all fields!
attr.mq_maxmsg  = 3;
attr.mq_msgsize = 1024;

mqd_t mqd = mq_open(mq_name, O_RDWR | O_CREAT,
                    S_IRUSR | S_IWUSR, &attr);
if (mqd == (mqd_t) -1) { perror("mq_open"); return -1; }
```

**Send** (`mq_send.c`): `./mq_send "hello" 0`

```c
mqd_t mqd = mq_open("/mq", O_WRONLY);
char *msg = argv[1];
int prio = atoi(argv[2]);
mq_send(mqd, msg, strlen(msg), prio);
```

**Receive** (`mq_recv.c`): `./mq_recv`

```c
mqd_t mqd = mq_open("/mq", O_RDONLY);
struct mq_attr attr;
mq_getattr(mqd, &attr);
size_t len = attr.mq_msgsize;
char buf[len];                      // VLA
unsigned int prio;                  // the API uses unsigned int
ssize_t r = mq_receive(mqd, buf, len, &prio);
write(STDOUT_FILENO, buf, r);       // exactly r bytes, no '\0' assumed
```

Try: send `"a"` with priority 0, `"b"` with priority 1, then receive twice — `"b"`
comes first.

Cleanup: `mq_unlink("/mq")`, `mq_close(mqd)`.

---

## 3. POSIX semaphores

A semaphore is an integer that never goes below 0:

* `sem_wait()` (P): decrement; if it is 0, block until someone posts.
* `sem_post()` (V): increment; wake a waiter if there is one.
* `sem_getvalue()`: read the current value. On Linux, if waiters exist, it
  returns 0 (POSIX allows `-N` on other systems).

Semaphores are used for **synchronization**, not data transfer. Common uses:
limit concurrency (parking slots), signal "data ready", protect a shared buffer
(together with shared memory), implement a barrier.

### Named semaphores (between unrelated processes)

```c
sem_t *sem_open(const char *name, int oflag, mode_t mode, unsigned int value);
int sem_wait(sem_t *sem);
int sem_trywait(sem_t *sem);                 // non-blocking, EAGAIN if 0
int sem_timedwait(sem_t *sem, const struct timespec *abs_timeout);
int sem_post(sem_t *sem);
int sem_getvalue(sem_t *sem, int *value);
int sem_close(sem_t *sem);
int sem_unlink(const char *name);
```

* `sem_open("/sem", O_CREAT | O_EXCL, S_IRUSR | S_IWUSR, n)` creates with value `n`.
* `sem_open("/sem", 0)` attaches to an existing semaphore.
* Returns `SEM_FAILED` on error (not `NULL`).
* Named semaphores persist until `sem_unlink`; `sem_close` only drops the handle.

### Unnamed semaphores (threads, or forked children)

```c
sem_t sem;
sem_init(&sem, 0, n);      // pshared = 0: threads of this process
sem_wait(&sem);
sem_post(&sem);
sem_destroy(&sem);
```

`pshared != 0` puts the semaphore in shared memory so separate processes can use
it (the `sem_t` must itself be in a shared mapping).

### The parking examples

The class models a car park with `n_slots` spaces and `n_cars` cars.

**Threads** (`sem.c`): one process, a global unnamed semaphore.

```c
sem_t sem;
sem_init(&sem, 0, n_slots);        // pshared = 0

void *run_car(void *arg) {
    while (1) {
        sem_wait(&sem);            // enter, block if full
        sleep(random() % 10);      // parking
        sem_post(&sem);            // leave
        sleep(random() % 10);      // driving
    }
}

for (int i = 0; i < n_cars; i++) {
    pthread_t t;
    pthread_create(&t, NULL, run_car, NULL);
    pthread_detach(t);
}
while (1) {
    int val;
    sem_getvalue(&sem, &val);
    printf("%d\n", val);
    sleep(1);
}
```

**Processes** (`semproc.c`): a named semaphore, forked children.

```c
sem_unlink("/sem");
sem_t *sem = sem_open("/sem", O_RDWR | O_CREAT | O_EXCL,
                      S_IRUSR | S_IWUSR, n_slots);
if (sem == SEM_FAILED) { perror("sem_open"); return -1; }

for (int i = 0; i < n_cars; i++) {
    if (fork() == 0) {
        while (1) {
            sem_wait(sem);
            sleep(random() % 10);
            sem_post(sem);
            sleep(random() % 10);
        }
    }
}
while (1) {
    int val;
    sem_getvalue(sem, &val);
    printf("%d\n", val);
    sleep(1);
}
```

**Creator** (`parking.c`): creates the named semaphore and prints its value.

**External car** (`car.c`): attaches with `sem_open("/sem", O_RDWR)` and loops
`wait/post`. You can start additional cars from other terminals.

Why `n_cars` can exceed `n_slots`: at most `n_slots` cars are inside; the rest
block in `sem_wait`. `sem_getvalue` shows the free slots.

> The teacher compiles semaphore code with `-pthread` (slides). On modern glibc
> this is usually also needed/linked; on older systems `-lrt` was used for named
> semaphores. Use `-pthread` to be safe.
>
> Under strict `-std=c99`, `random()` needs `_DEFAULT_SOURCE` (or use `rand()`),
> and `ftruncate()`/`shm_open()` need `_XOPEN_SOURCE 500` or a POSIX feature
> macro. The example files define the needed macros; compile with `-std=gnu99`
> if you prefer the GNU defaults.

---

## 4. POSIX shared memory

Shared memory maps the same physical pages into several processes. It is the
fastest IPC (no syscall per access), but **you must synchronize access yourself**
(usually with a semaphore). Reading is not destructive.

### API

```c
int   shm_open(const char *name, int oflag, mode_t mode);  // fd
int   ftruncate(int fd, off_t length);                     // set size
void *mmap(void *addr, size_t length, int prot, int flags, int fd, off_t offset);
int   munmap(void *addr, size_t length);
int   shm_unlink(const char *name);
```

* `shm_open` returns a file descriptor; the object initially has size 0.
* `ftruncate` sets the size **before** mapping/using it.
* `mmap(..., MAP_SHARED, fd, 0)` maps it shared; `MAP_PRIVATE` would copy-on-write.
* `mmap` returns `MAP_FAILED` (`(void *) -1`) on error.
* `shm_unlink` removes the name; existing mappings stay valid until `munmap`.
* `fstat(fd, &st)` gives `st.st_size` if you don't know the size.

### The teacher's examples

**Writer** (`shmw.c`):

```c
int fd = shm_open("/shm", O_CREAT | O_RDWR, S_IRUSR | S_IWUSR);
size_t size = sizeof(int);
ftruncate(fd, size);                       // object starts at size 0!
int *p = mmap(NULL, size, PROT_READ | PROT_WRITE,
              MAP_SHARED, fd, 0);
*p = 3;
```

**Reader** (`shmr.c`):

```c
int fd = shm_open("/shm", O_RDWR, 0);
size_t size = sizeof(int);
int *p = mmap(NULL, size, PROT_READ | PROT_WRITE,
              MAP_SHARED, fd, 0);
printf("%d\n", *p);                        // 3
```

Cleanup: `munmap(p, size); close(fd); shm_unlink("/shm");`. The writer example
leaves the object in `/dev/shm/shm`; unlink it between runs.

### Shared memory + semaphore

Shared memory gives no atomicity. Protect a shared counter with an unnamed
semaphore placed in the same mapping:

```c
struct shared {
    sem_t lock;
    int   counter;
};

int fd = shm_open("/shm", O_CREAT | O_RDWR, S_IRUSR | S_IWUSR);
ftruncate(fd, sizeof(struct shared));
struct shared *s = mmap(NULL, sizeof *s, PROT_READ | PROT_WRITE,
                        MAP_SHARED, fd, 0);
sem_init(&s->lock, 1, 1);        // pshared = 1: shared between processes
sem_wait(&s->lock);
s->counter++;
sem_post(&s->lock);
```

The `pshared = 1` is the important exam detail.

---

## 5. Choosing the right mechanism

| need | mechanism |
|------|-----------|
| stream of bytes, related processes | pipe |
| stream of bytes, unrelated processes | FIFO |
| local or network byte stream / messages | socket |
| discrete messages with priorities | POSIX message queue |
| limit concurrency / signal events | semaphore |
| large/fast shared data | shared memory (+ semaphore) |

---

## 6. Common bugs

| bug | consequence |
|-----|-------------|
| leftover `/mq`, `/sem`, `/shm` | `EEXIST` / open fails; unlink first |
| `attr` not zeroed | garbage `mq_maxmsg`/`mq_msgsize` |
| `mq_msgsize` too small | `EMSGSIZE` on send/receive |
| printing a message with `%s` | no `'\0'`; use the returned length |
| forgetting `ftruncate` | mapping size 0 / `SIGBUS` on access |
| `MAP_PRIVATE` instead of `MAP_SHARED` | processes don't see each other's writes |
| no semaphore around shared memory | race condition |
| `sem_wait` more often than `sem_post` | blocked forever (deadlock-like) |
| `sem_open` result compared to `NULL` | must compare to `SEM_FAILED` |
| no `sem_unlink` / `shm_unlink` | object persists, next run fails |
| `-lrt`/`-pthread` missing | link errors on older glibc |

---

## 7. Exam patterns to memorize

### Message queue producer/consumer

```
mq_open(name, O_WRONLY|O_CREAT, mode, &attr)  // or O_RDONLY
mq_send(mqd, msg, strlen(msg), prio)
mq_receive(mqd, buf, mq_msgsize, &prio)
mq_close(mqd); mq_unlink(name)
```

### Semaphore limit

```
sem_init(&sem, 0, n)          // threads
sem_open(name, O_CREAT|O_EXCL, mode, n)  // processes
sem_wait(&sem) ... sem_post(&sem)
sem_destroy / sem_close + sem_unlink
```

### Shared memory

```
shm_open(name, O_CREAT|O_RDWR, mode)
ftruncate(fd, size)
p = mmap(NULL, size, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0)
/* use p */
munmap(p, size); close(fd); shm_unlink(name)
```

---

## Self-check

1. What is the difference between a pipe and a message queue regarding message
   boundaries?
2. Which message is received first when priorities differ?
3. What does `mq_receive` return if the buffer is smaller than the message?
4. What does `sem_wait` do when the value is 0? What wakes it?
5. Named vs unnamed semaphore: when do you use which? What is `pshared`?
6. Why does a new shared-memory object have size 0, and which call fixes that?
7. Why is `MAP_SHARED` essential, and why is a semaphore usually needed?
8. What does `shm_unlink` do to processes that still have the mapping?
