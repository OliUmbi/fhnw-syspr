# Lesson 12 — Terminals

**Goal:** understand how terminal input/output reaches a process, how to change
terminal behaviour (termios), and how to build ASCII UIs with ncurses and PTYs.

---

## 1. Terminal basics

A **terminal** is the user/computer interface for ASCII input and output.
Historically it was a serial RS-232 device (e.g. DEC VT100, 24×80 characters).
Today **pseudo-terminals (PTYs)** emulate that hardware.

* `/dev/tty` — the controlling terminal of the current process.
* `/dev/ttyN` — virtual consoles.
* `/dev/pts/N` — pseudo-terminal subordinate devices.
* `/dev/ttyS0`, `/dev/serial0` — serial ports (see lesson 14).

### TTY driver and line discipline

The kernel TTY driver sits between the device and the process:

```
keyboard/display ── TTY driver (line discipline) ── read()/write() ── process
```

The **line discipline** does:

* input preprocessing (e.g. `CR` → `NL`, erase/kill editing),
* echo (copy input to output),
* control-character handling (`Ctrl-C` → `SIGINT`, `Ctrl-Z` → `SIGTSTP`),
* output postprocessing (`NL` → `CR NL`),
* buffering (input/output queues).

A process reading a terminal sees the *cooked* result, not raw keystrokes, unless
the mode is changed.

---

## 2. termios

```c
#include <termios.h>

int tcgetattr(int fd, struct termios *t);              // read current settings
int tcsetattr(int fd, int actions, const struct termios *t);  // apply

struct termios {
    tcflag_t c_iflag;   // input modes
    tcflag_t c_oflag;   // output modes
    tcflag_t c_cflag;   // control modes (baud, bits, parity)
    tcflag_t c_lflag;   // local modes (canonical, echo, signals)
    cc_t     c_cc[NCCS];// special characters
};
```

`actions`:

| value | when applied |
|-------|--------------|
| `TCSANOW` | immediately |
| `TCSADRAIN` | after pending output is written |
| `TCSAFLUSH` | after output drained, discard pending input |

`tcsetattr` returns 0 if **at least one** change succeeded; read back with
`tcgetattr` and compare if you need certainty.

### Important flags

| field | flag | meaning |
|-------|------|---------|
| `c_lflag` | `ICANON` | canonical (line-by-line) input |
| `c_lflag` | `ECHO` | echo typed characters |
| `c_lflag` | `ISIG` | generate signals for `VINTR`/`VQUIT`/`VSUSP` |
| `c_lflag` | `IEXTEN` | extended processing (`VWERASE`, `VLNEXT`, ...) |
| `c_iflag` | `ICRNL` | map `CR` to `NL` on input |
| `c_iflag` | `IXON`/`IXOFF` | software flow control (`Ctrl-S`/`Ctrl-Q`) |
| `c_oflag` | `OPOST` | output postprocessing |
| `c_oflag` | `ONLCR` | map `NL` to `CR NL` on output |
| `c_cflag` | `CS8` | 8 data bits |
| `c_cflag` | `CREAD` | enable receiver |
| `c_cflag` | `CLOCAL` | ignore modem control lines |

### Special characters (`c_cc`)

| index | default | function |
|-------|---------|----------|
| `VINTR` | `^C` | `SIGINT` |
| `VQUIT` | `^\` | `SIGQUIT` |
| `VSUSP` | `^Z` | `SIGTSTP` |
| `VERASE` | `^?` | erase character |
| `VKILL` | `^U` | erase line |
| `VWERASE` | `^W` | erase word |
| `VEOF` | `^D` | end-of-file (canonical) |
| `VEOL` / `VEOL2` | — | end-of-line |
| `VSTART` / `VSTOP` | `^Q` / `^S` | flow control |
| `VMIN` / `VTIME` | — | noncanonical read control |

### Canonical vs. noncanonical

**Canonical (`ICANON`):** input is line-buffered. `read()` returns after a line
delimiter (`NL`, `EOL`, `EOL2`, `EOF`, or `CR` with `ICRNL`). The user can edit
before pressing Enter. This is the default shell mode.

**Noncanonical (`~ICANON`):** input is character-by-character. `VMIN` and `VTIME`
control `read()`:

| `VMIN` | `VTIME` | `read()` behaviour |
|--------|---------|--------------------|
| 0 | 0 | polling: return immediately with what is available |
| >0 | 0 | blocking: wait for at least `VMIN` bytes |
| 0 | >0 | timeout: wait up to `VTIME` (tenths of a second) |
| >0 | >0 | wait for `VMIN` bytes, with inter-byte timeout `VTIME` |

### Cooked / cbreak / raw

* **Cooked** ≈ canonical with default control characters.
* **Cbreak** = noncanonical, but signal characters (`ISIG`) still work.
* **Raw** = noncanonical with all input/output processing off (every byte,
  including `Ctrl-C`, is passed through).

ncurses provides `cbreak()` and `raw()`.

### Turning echo off (the `no_echo.c` pattern)

```c
struct termios t, backup;
tcgetattr(STDIN_FILENO, &t);
backup = t;                    // save original
t.c_lflag &= ~ECHO;            // clear only ECHO
tcsetattr(STDIN_FILENO, TCSAFLUSH, &t);

/* read a password / keypress */

tcsetattr(STDIN_FILENO, TCSANOW, &backup);   // restore
```

If the program crashes before restoring, the terminal stays broken; `stty sane`
fixes it.

### Changing the interrupt key (the `new_intr.c` pattern)

```c
struct termios t;
tcgetattr(STDIN_FILENO, &t);
t.c_cc[VINTR] = 'x';           // e.g. Ctrl-X instead of Ctrl-C
tcsetattr(STDIN_FILENO, TCSAFLUSH, &t);
/* ... */
/* restore: tcsetattr(..., &original); or shell: stty sane */
```

### Line speed and control

```c
speed_t cfgetispeed(const struct termios *t);
speed_t cfgetospeed(const struct termios *t);
int cfsetispeed(struct termios *t, speed_t s);
int cfsetospeed(struct termios *t, speed_t s);

int tcsendbreak(int fd, int duration_ms);
int tcdrain(int fd);                          // wait until output sent
int tcflush(int fd, int queue_selector);      // TCIFLUSH/TCOFLUSH/TCIOFLUSH
int tcflow(int fd, int action);               // TCOON/TCOOFF/TCION/TCIOFF
```

### `stty`

`stty -a` shows the same settings from the shell; `stty sane` restores defaults.

---

## 3. Identifying a terminal

```c
int isatty(int fd);          // 1 if fd is a terminal, 0 otherwise
char *ttyname(int fd);      // e.g. "/dev/pts/0", NULL if not a tty
```

```c
int is_tty = isatty(STDIN_FILENO);
char *name = ttyname(STDIN_FILENO);
printf("%s is %sa tty\n", name, is_tty ? "" : "not ");
```

`ttyname` can return `NULL`; printing it with `%s` is undefined. Check first.

### Window size and `SIGWINCH`

```c
#include <sys/ioctl.h>

struct winsize ws;
ioctl(STDIN_FILENO, TIOCGWINSZ, &ws);
printf("%d rows, %d cols\n", ws.ws_row, ws.ws_col);
```

When the window is resized, the kernel sends `SIGWINCH`. Install a handler if the
UI must re-layout. `LINES` and `COLS` in curses are updated by the library.

---

## 4. ncurses

Compile with `-lncurses` (slides use `-lcurses`); install `libncurses-dev`.

### Lifecycle

```c
WINDOW *win = initscr();   // initialize screen
cbreak();                  // noncanonical, signals still work
noecho();                  // don't echo input
keypad(stdscr, TRUE);      // enable arrow/function keys
/* ... draw and read ... */
endwin();                  // restore terminal
```

### Common calls

| call | purpose |
|------|---------|
| `initscr()` | initialize, return main window |
| `endwin()` | restore terminal |
| `refresh()` | flush changes to screen |
| `clear()` | clear screen |
| `move(y, x)` | move cursor |
| `printw(fmt, ...)` | formatted output at cursor |
| `mvprintw(y, x, fmt, ...)` | move + print |
| `addstr(s)` / `mvaddstr(y, x, s)` | output string |
| `getch()` | read one key (blocking) |
| `cbreak()` / `raw()` | input mode |
| `noecho()` | disable echo |
| `getmaxyx(win, rows, cols)` | window size |
| `delch()` / `insch(c)` | delete/insert character at cursor |
| `attron(attr)` / `attroff(attr)` / `attrset(attr)` | attributes |
| `start_color()` | enable colors |
| `init_pair(n, fg, bg)` | define color pair `n` |
| `COLOR_PAIR(n)` | attribute for pair `n` |

Colors: `COLOR_BLACK`, `COLOR_RED`, `COLOR_GREEN`, `COLOR_YELLOW`,
`COLOR_BLUE`, `COLOR_MAGENTA`, `COLOR_CYAN`, `COLOR_WHITE`.

### `color.c` example

```c
initscr();
start_color();
init_pair(1, COLOR_BLACK, COLOR_RED);
init_pair(2, COLOR_BLACK, COLOR_GREEN);

attron(COLOR_PAIR(1));
printw("black on red\n");
attron(COLOR_PAIR(2));
printw("black on green\n");
refresh();
getch();
endwin();
```

Pitfall: `attron` **ORs** attributes. The second `attron` keeps pair 1 active and
adds pair 2; use `attrset(COLOR_PAIR(2))` (or `attroff` first) to replace.

### `curses.c` example

A small drawing program:

```c
wnd = initscr();
cbreak();
noecho();
getmaxyx(wnd, nrows, ncols);
clear();
refresh();

r = 0; c = 0;
while (1) {
    d = getch();
    if (d == 'q') break;
    move(r, c);
    delch(); insch(d);
    refresh();
    r++;
    if (r == nrows) { r = 0; c++; if (c == ncols) c = 0; }
}
endwin();
```

It reads keys without Enter (`cbreak`), does not echo them (`noecho`), and draws
them column by column.

### `psax.c` example

A curses process viewer:

1. `popen("ps ax", "r")` runs `ps` and gives a `FILE *` to its stdout.
2. `fgets` reads lines into `cmdoutlines`.
3. curses displays the tail of the list, highlights one line with `A_BOLD`.
4. Keys: `u`/`d` move, `k` kills the highlighted PID with `kill(pid, 9)`,
   `r` re-runs, `q` quits.

Teaching points / bugs in the demo:

* Use `pclose(p)`, not `close(p)`, for a `popen` stream.
* `strncpy(dst, src, COLS)` may not NUL-terminate; set `dst[COLS-1] = '\0'`.
* `cmdoutlines[row][MAXCOL-1] = 0` is the wrong index; use the actual length or
  `COLS-1`.
* `strtok` modifies the line; parse the PID before reusing the string.
* `kill(pid, 9)` is `SIGKILL` (cannot be caught); a real tool would confirm.

---

## 5. Pseudo-terminals (PTYs)

A PTY is a pair:

* **master** device — used by the terminal emulator (xterm, sshd, tmux),
* **subordinate** (slave) device — used by the terminal-oriented program
  (`/dev/pts/N`).

They are connected bidirectionally through a kernel IPC channel plus a line
discipline. The actual terminal emulation (rendering, keyboard, escape
sequences) happens in **user space**.

```
terminal emulator  <->  PTY master  <->  line discipline  <->  PTY subordinate  <->  shell/vi/...
```

This is how SSH works: `sshd` allocates a PTY, the remote shell thinks it talks to
a real terminal, and the bytes travel over the network socket to the local `ssh`
client, which talks to the local terminal.

### Past-exam statements (true/false)

| statement | answer | why |
|-----------|--------|-----|
| A PTY connects keyboard hardware directly to a user-space process. | **No** | the kernel TTY driver/line discipline sits in between; the emulator reads hardware |
| A PTY consists of a master and several subordinate devices. | **No** | one master is paired with one subordinate per PTY |
| A PTY lets a user-space process "type" characters. | **Yes** | the emulator writes to the master; the program reads them from the subordinate |
| A PTY enables terminal-oriented programs over SSH. | **Yes** | sshd provides a PTY so the remote program sees a terminal |

---

## 5.1 Case study: `kilo.c`

The repo contains `kilo/kilo.c`, the small `kilo` text editor used in the
“Terminals” hands-on. It is a compact example of every terminal concept above:

| code | terminal concept |
|------|------------------|
| `isatty(STDIN_FILENO)` | refuse to run if stdin is not a terminal |
| `atexit(editorAtExit)` | restore the terminal even on normal exit |
| `tcgetattr(fd, &orig_termios)` | save the original settings |
| `raw.c_iflag &= ~(BRKINT, ICRNL, INPCK, ISTRIP, IXON)` | disable input translation/flow control |
| `raw.c_oflag &= ~OPOST` | disable output postprocessing |
| set `CS8` in `c_cflag` | 8-bit characters |
| `raw.c_lflag &= ~(ECHO, ICANON, IEXTEN, ISIG)` | no echo, no line mode, no `Ctrl-C`/`Ctrl-Z` signals |
| `raw.c_cc[VMIN] = 0; raw.c_cc[VTIME] = 1;` | nonblocking-ish read with a 100 ms timeout |
| `tcsetattr(fd, TCSAFLUSH, &raw)` | switch to raw mode |
| `read(fd, &c, 1)` + escape parsing | read keys one byte at a time, decode arrow/function keys |
| `ioctl(1, TIOCGWINSZ, &ws)` | get rows/cols; fallback queries the terminal with ANSI escapes |
| `signal(SIGWINCH, handleSigWinCh)` | re-query size and redraw on resize |
| `write(STDOUT_FILENO, ...)` | emit the editor’s output buffer directly |

The important exam takeaway: a full-screen terminal program **must** save
`termios`, switch to raw/noncanonical mode, restore it via `atexit`, read byte by
byte (with `VMIN`/`VTIME`), and handle `SIGWINCH`.

---

## 6. Common bugs

| bug | consequence |
|-----|-------------|
| not restoring termios on exit | broken shell; use `stty sane` |
| clearing all `c_lflag` instead of `~ECHO` | canonical mode/signals break |
| forgetting `refresh()` in curses | nothing appears |
| using `printf` in curses | writes outside the curses screen |
| `getch()` without `cbreak()` | needs Enter |
| `attron` instead of `attrset` | attributes accumulate |
| `ttyname` returning NULL printed with `%s` | undefined behaviour |
| `tcsetattr` return ignored | settings may not be applied |
| `ioctl` with wrong struct | garbage window size |

---

## 7. Exam patterns to memorize

### Disable echo temporarily

```
tcgetattr(0, &t); backup = t;
t.c_lflag &= ~ECHO;
tcsetattr(0, TCSAFLUSH, &t);
...
tcsetattr(0, TCSANOW, &backup);
```

### Raw/cbreak key reading

```
initscr(); cbreak(); noecho();
int c = getch();
endwin();
```

### Identify a tty

```
isatty(fd); ttyname(fd);
```

### Window size

```
ioctl(fd, TIOCGWINSZ, &ws); ws.ws_row; ws.ws_col;
```

---

## Self-check

1. What does the line discipline do? Name four jobs.
2. Canonical vs noncanonical: how does `read()` behave in each?
3. What do `VMIN` and `VTIME` mean? Give the four combinations.
4. Which flags disable echo, canonical mode, and signal generation?
5. Why must you save and restore `struct termios`?
6. What is the difference between cooked, cbreak, and raw mode?
7. Why is `refresh()` needed in curses?
8. How does a PTY let `vi` run over SSH?
9. Why is "a PTY has several subordinate devices" false?
