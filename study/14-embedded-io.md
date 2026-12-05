# Lesson 14 — Further Kinds of I/O (Raspberry Pi)

**Goal:** read/write GPIO pins and serial devices on an embedded Linux board.
This lesson is an outlook; it is less likely to be a big part of Assessment II,
but it shows how the POSIX I/O model extends to devices.

---

## 1. GPIO

**GPIO** = General Purpose Input/Output: CPU pins that can be configured as
digital input or output. The Raspberry Pi has digital 3.3 V pins (no analog
inputs). Pin numbering and functions are hardware-specific.

```c
#include <wiringPi.h>

int main(void) {
    wiringPiSetup();          // initialize wiringPi numbering
    pinMode(0, OUTPUT);       // wiringPi pin 0 (BCM 17, header pin 11)
    while (1) {
        digitalWrite(0, HIGH); // 3.3 V
        delay(500);            // milliseconds
        digitalWrite(0, LOW);  // 0 V
        delay(500);
    }
}
```

* `wiringPiSetup()` uses wiringPi's own pin numbers; `wiringPiSetupGpio()` uses
  BCM numbers; `wiringPiSetupPhys()` uses header pin numbers.
* `pinMode(pin, INPUT | OUTPUT | PWM_OUTPUT | GPIO_CLOCK)`.
* `digitalRead(pin)` returns `HIGH`/`LOW`.
* `delay(ms)` busy-waits; `delayMicroseconds(us)` for short delays.
* GPIO usually needs root (or a udev rule / `gpio` group).

### Button + LED

```c
wiringPiSetup();
pinMode(2, INPUT);            // button (BCM 27)
pinMode(0, OUTPUT);           // LED (BCM 17)
while (1) {
    int pressed = digitalRead(2);
    digitalWrite(0, pressed ? HIGH : LOW);
}
```

Wire the button with a pull-up/pull-down resistor (10 kΩ) so the input is never
floating. Disconnect power while wiring.

### Alternatives to wiringPi

* **sysfs**: `/sys/class/gpio/export`, `direction`, `value` (deprecated on newer
  kernels).
* **libgpiod**: `/dev/gpiochipN`, `gpioinfo`, `gpioget`, `gpioset`.
* Memory-mapped GPIO registers, `ioctl()` on `/dev/gpiochipN`.
* `pigpio` daemon for PWM/interrupts.

---

## 2. UART / serial

**UART** = Universal Asynchronous Receiver/Transmitter: a simple serial protocol
(TX/RX, agreed baud rate, no shared clock). On the Pi it can be on GPIO pins or
over USB.

```c
#include <wiringSerial.h>

int fd = serialOpen("/dev/serial0", 9600);   // 8N1, no flow control
if (fd == -1) { perror("serialOpen"); return -1; }

int ch = serialGetchar(fd);                  // blocking read of one byte
while (ch != -1) {
    putchar(ch);
    ch = serialGetchar(fd);
}
serialClose(fd);
```

WiringPi serial helpers:

| call | purpose |
|------|---------|
| `serialOpen(device, baud)` | open (`/dev/serial0`, `/dev/ttyAMA0`, `/dev/ttyS0`) |
| `serialClose(fd)` | close |
| `serialGetchar(fd)` | read one byte (blocking; -1 on error) |
| `serialPutchar(fd, c)` | write one byte |
| `serialPuts(fd, s)` | write a string |
| `serialPrintf(fd, fmt, ...)` | formatted write |
| `serialDataAvail(fd)` | bytes available |
| `serialFlush(fd)` | discard buffers |

The device/baud depend on the board and configuration. Enable the UART and disable
the serial console:

```sh
sudo raspi-config    # Interface Options > Serial > login shell? No, hardware? Yes
```

### GPS example

A u-blox PAM-7Q GPS outputs **NMEA 0183** sentences (ASCII lines like
`$GPGGA,...`) at 9600 baud.

```
Pi 3.3V  <-> GPS VCC      (never 5 V!)
Pi GND   <-> GPS GND
Pi TX    <-> GPS RX
Pi RX    <-> GPS TX
```

```c
#define SERIAL_DEVICE "/dev/serial0"
#define BAUD_RATE 9600

int fd = serialOpen(SERIAL_DEVICE, BAUD_RATE);
if (fd == -1) { perror("serialOpen"); exit(-1); }
int ch = serialGetchar(fd);
while (ch != -1) {
    putchar(ch);
    ch = serialGetchar(fd);
}
perror("serialGetchar");
exit(-1);
```

The program is a transparent bridge: every byte from the GPS goes to stdout.

---

## 3. Other I/O models

| mechanism | example | notes |
|-----------|---------|-------|
| `read`/`write` on `/dev` or `/sys` | `/sys/class/thermal/thermal_zone0/temp` | simple text/binary device files |
| `ioctl` | `TIOCGWINSZ`, GPIO, network interface | device-specific control |
| `mmap` | framebuffer `/dev/fb0`, GPIO registers | direct memory access |
| `select`/`poll`/`epoll` | many fds, event loop | wait for readiness |
| SPI | `/dev/spidev0.0` | synchronous, fast, sensors/displays |
| I2C | `/dev/i2c-1` | two-wire bus, many devices |
| PWM | sysfs / wiringPi | LED dimming, motors, servos |
| Analog input | Arduino via USB/UART | Pi has no ADC |

General pattern: a device is often just a file descriptor, so `open`/`read`/
`write`/`close` and `ioctl` apply.

---

## 4. Build and permissions

```sh
gcc -o blink blink.c -lwiringPi
gcc -o gps gps.c -lwiringPi
sudo ./blink          # GPIO often needs root
```

wiringPi is deprecated/community-maintained; on newer Raspberry Pi OS use
`libgpiod` or `pigpio` if wiringPi is unavailable. The concepts (pin mode,
digital write, serial open/read) remain the same.

---

## Self-check

1. What is the difference between GPIO input and output?
2. Why is a pull-up/pull-down resistor needed for a button?
3. What do TX/RX/GND/VCC connect to when connecting a GPS to the Pi?
4. Why must the GPS VCC be 3.3 V, not 5 V?
5. Which wiringPi calls configure and write a pin?
6. Which calls open and read a serial device?
7. Why can a device often be handled with `open`/`read`/`write`?
