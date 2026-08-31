# ATmega328P: Arduino vs Bare Metal

**A controlled comparison of Arduino framework and bare-metal AVR C on the same ATmega328P application.**

[![MCU](https://img.shields.io/badge/MCU-ATmega328P-blue)]()
[![Clock](https://img.shields.io/badge/Clock-16%20MHz-green)]()
[![Language](https://img.shields.io/badge/Bare%20Metal-C-orange)]()
[![Arduino](https://img.shields.io/badge/Arduino-C%2B%2B-00979D)]()

---

## Quick Start

This repository contains two implementations of the same embedded application for the **ATmega328P**:

* **Arduino implementation** — Arduino framework and APIs
* **Bare-metal implementation** — direct AVR peripheral and register access

Both implementations run on the same MCU, at the same clock frequency, and perform the same application tasks.

```text
ATmega328P @ 16 MHz

        SAME APPLICATION
               │
       ┌───────┴───────┐
       │               │
   Arduino          Bare Metal
   Framework         AVR C
       │               │
       └───────┬───────┘
               │
          ATmega328P
```

### Repository

```bash
git clone https://github.com/<your-username>/atmega328p-arduino-vs-baremetal.git
cd atmega328p-arduino-vs-baremetal
```

---

## The Experiment

The question behind this project is simple:

> **What changes when the same application moves from a high-level embedded framework to direct hardware control?**

The application was deliberately kept simple:

* LED control
* Push-button input
* Button debouncing
* 1-second timing
* Counter
* UART transmission at 9600 baud

The hardware remains constant.

The implementation changes.

### Arduino

```cpp
digitalWrite(LED_PIN, HIGH);
```

### Bare Metal

```c
PORTB |= (1 << PB5);
```

Both statements ultimately control the same physical GPIO.

The difference is the amount of software between the application and the hardware.

---

## Hardware

| Parameter     | Configuration    |
| ------------- | ---------------- |
| MCU           | ATmega328P       |
| Board         | Arduino UNO      |
| CPU frequency | 16 MHz           |
| Flash         | 32 KB            |
| SRAM          | 2 KB             |
| LED           | D13 / PB5        |
| Button        | D2 / PD2         |
| UART TX       | D1 / PD1         |
| UART RX       | D0 / PD0         |
| UART          | 9600 baud, 8-N-1 |

---

## Implementations

### Arduino

The Arduino version uses the Arduino framework:

```text
setup()
loop()
digitalWrite()
digitalRead()
millis()
Serial
```

Source:

[`arduino/benchmark.ino`](arduino/benchmark.ino)

### Bare Metal

The bare-metal version configures the ATmega328P directly:

```text
GPIO registers
Timer1
UART registers
Interrupts
AVR-GCC
```

Source:

[`bare-metal/main.c`](bare-metal/main.c)

---

# Benchmark

The comparison focuses on three areas:

1. **Memory footprint**
2. **Execution overhead**
3. **Hardware-level control**

## Results

> **Note:** Flash and SRAM values shown here are theoretical/representative estimates for the application. Replace them with measured build results when reproducing the experiment.

| Metric                |  Arduino | Bare Metal |
| --------------------- | -------: | ---------: |
| Flash available       |    32 KB |      32 KB |
| SRAM available        |     2 KB |       2 KB |
| Estimated Flash used  |    ~3 KB |      ~1 KB |
| Estimated SRAM used   |   ~150 B |      ~30 B |
| GPIO operation        |  ~3.2 µs |  ~0.125 µs |
| GPIO CPU cycles       |      ~51 |          2 |
| Relative GPIO speed   |       1× |  **25.6×** |
| UART byte @ 9600 baud | 1.042 ms |   1.042 ms |

### GPIO

The most visible difference is GPIO access.

Arduino:

```cpp
digitalWrite(13, HIGH);
```

Bare metal:

```c
PORTB |= (1 << PB5);
```

A commonly reported ATmega328P measurement puts the Arduino `digitalWrite()` operation at approximately **3.2 µs**, while a direct register operation can take approximately **0.125 µs** at 16 MHz.

That represents roughly:

```text
3.2 / 0.125 ≈ 25.6×
```

for this particular operation.

This should **not** be interpreted as "bare metal firmware is always 25.6× faster."

It demonstrates the overhead associated with this particular abstraction.

---

# Memory

The ATmega328P provides:

```text
32 KB Flash
2 KB SRAM
```

On a resource-constrained MCU, these limits become important as firmware grows.

The estimated application footprint used for this comparison is:

```text
             Arduino       Bare Metal

Flash        ~3 KB          ~1 KB
SRAM         ~150 B         ~30 B
```

The purpose of the comparison is not to claim that every Arduino application will consume exactly these amounts.

The purpose is to illustrate the potential cost of framework and library infrastructure compared with a deliberately minimal implementation.

---

# Why Is Arduino Slower Here?

Arduino provides abstraction.

For example:

```cpp
digitalWrite(13, HIGH);
```

allows the developer to work with an Arduino pin number instead of knowing:

```text
PORTB
PB5
```

The abstraction is useful.

But it also means that the framework has to perform additional work before modifying the hardware register.

The bare-metal implementation can directly express the hardware operation:

```c
PORTB |= (1 << PB5);
```

The trade-off is therefore:

```text
Arduino

Abstraction
     ↓
Convenience
     ↓
Rapid development
```

versus:

```text
Bare Metal

Direct hardware access
     ↓
More responsibility
     ↓
More control
```

---

# UART: An Important Control

It would be misleading to claim that bare metal makes **everything** faster.

Both implementations transmit UART data at:

```text
9600 baud
8-N-1
```

A UART frame contains 10 bits:

```text
1 start + 8 data + 1 stop
```

Therefore:

```text
10 / 9600 = 1.0417 ms
```

So:

**1 byte ≈ 1.042 ms**

The physical transmission time is the same.

The MCU cannot transmit a 9600-baud byte faster simply because the firmware is bare metal.

This is why the experiment distinguishes between:

**hardware-limited operations**

and

**software overhead.**

---

# Reproduce the Experiment

The experiment is designed to be reproducible.

You can build and test both implementations using an Arduino UNO and a standard AVR development environment.

## 1. Arduino

Open:

```text
arduino/benchmark.ino
```

in Arduino IDE.

Select:

```text
Board: Arduino Uno
Processor: ATmega328P
```

Compile the project.

The Arduino IDE reports:

```text
Sketch uses XXXX bytes
Global variables use XXX bytes
```

Record these values.

---

## 2. Bare Metal

Install:

* AVR-GCC
* AVR-libc
* GNU Make

Check:

```bash
avr-gcc --version
avr-size --version
make --version
```

Build:

```bash
cd bare-metal
make
```

Then inspect the generated ELF:

```bash
avr-size -C --mcu=atmega328p main.elf
```

Record:

```text
Flash
.data
.bss
SRAM
```

---

## 3. Program Both Firmware Versions

Flash the Arduino implementation to the UNO.

Verify:

* LED behavior
* Button behavior
* Counter
* UART output

Then flash the bare-metal `.hex` file.

Verify the same behavior.

The application behavior should remain equivalent.

---

# Measuring GPIO Performance

For a physical timing experiment, use a:

* Logic analyzer, or
* Oscilloscope

A second GPIO is used as a measurement marker.

```text
TEST GPIO HIGH
       │
       ▼
Operation under test
       │
       ▼
TEST GPIO LOW
```

Measure the resulting pulse width.

For Arduino:

```cpp
digitalWrite(TEST_PIN, HIGH);

digitalWrite(13, HIGH);

digitalWrite(TEST_PIN, LOW);
```

For bare metal:

```c
PORTD |= (1 << TEST_PIN);

PORTB |= (1 << PB5);

PORTD &= ~(1 << TEST_PIN);
```

Repeat the measurement several times and record the result.

---

# Measuring Flash and SRAM

For the bare-metal build:

```bash
avr-size -C --mcu=atmega328p main.elf
```

The important sections are:

```text
.text
.data
.bss
```

For the Arduino build, use the memory report shown after compilation.

Record the results in:

[`benchmark/results.md`](benchmark/results.md)

---

# Project Structure

```text
.
├── arduino/
│   └── benchmark.ino
│
├── bare-metal/
│   ├── main.c
│   └── Makefile
│
├── benchmark/
│   ├── results.md
│   └── methodology.md
│
├── docs/
│   └── experiment-setup.png
│
├── LICENSE
└── README.md
```

---

# What This Experiment Demonstrates

This experiment is not simply:

```text
Arduino vs C
```

It is primarily:

```text
Higher-level framework
          vs
Direct hardware control
```

C++ itself does not inherently make the MCU slower.

For example, C++ can perform the same direct register operation:

```cpp
PORTB |= (1 << PB5);
```

The interesting comparison is therefore the **abstraction layer and the implementation behind the API**.

---

# When Does Bare Metal Make Sense?

Arduino is extremely useful when:

* Prototyping quickly
* Learning embedded programming
* Testing an idea
* Working with existing libraries
* Development time matters more than absolute resource efficiency

Bare-metal development becomes particularly valuable when:

* Flash is constrained
* SRAM is constrained
* Timing is critical
* Deterministic behavior matters
* Peripheral configuration needs fine control
* Framework overhead needs to be minimized
* The firmware is being optimized for a specific MCU

In production embedded systems, the choice is not always binary.

Depending on the product, engineers may use:

```text
Bare Metal
     │
HAL
     │
RTOS
     │
Application
```

The appropriate abstraction level depends on the requirements.

---

# Key Takeaway

The ATmega328P did not change.

The clock did not change.

The application did not change.

Only the software abstraction changed.

That difference can have measurable consequences in:

**Memory → Timing → CPU utilization → Hardware control**

The goal of this project is to make that difference visible at the firmware level.

---

## Documentation

* [Benchmark methodology](benchmark/methodology.md)
* [Benchmark results](benchmark/results.md)
* [Arduino implementation](arduino/benchmark.ino)
* [Bare-metal implementation](bare-metal/main.c)

---

## Contributing

If you reproduce the experiment using a different:

* Arduino core version
* AVR-GCC version
* optimization setting
* ATmega328P clock
* implementation

feel free to submit the results.

Different toolchains and implementations may produce different numbers.

The important part is to document the conditions under which the measurements were obtained.

---

## License

This project is released under the MIT License.

See [`LICENSE`](LICENSE) for details.
