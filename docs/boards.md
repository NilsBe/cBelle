# Boards

cBelle builds programs for six microcontroller boards: ESP32 and ESP32-S3 (Xtensa), ESP32-C3 and ESP32-S31 (RISC-V), and
Raspberry Pi Pico and Pico 2 (Arm Cortex-M). These boards have no operating system and no DLLs. A compiled program runs
on the **console of [Asmonite](https://github.com/NilsBe/asmonite)**, a shell stored in the board's flash with file
access, WiFi, and a debug monitor. The console loads the program into RAM, calls it, and regains control when it exits.

## Getting a program onto a board

1. Flash the console onto the board once. Asmonite does this via *Prepare Board* over USB without external tools.
2. Compile the program for the board: `cbelle blink.c blink --target pico -I lib/pico -I lib`. This produces a RAM
   image: at 0x20000000 on the Picos, at 0x40080000 in ESP32 IRAM, and at 0x40380000 on the C3, plus a map file when
   `--map` is passed.
3. Upload the image and run it with F9 in Asmonite, or store it in the board's filesystem. Once stored, typing `blink`
   in the console runs it like a command. With the map file, Asmonite debugs the C source with breakpoints,
   single-stepping, and variable inspection.

## Console functions

Programs reach console routines at fixed addresses. Placing `#pragma at <address>` above the declaration of a function
without a body pins it to that address:

```c
#pragma at 0x20039E20
void put_char(int c);
```

Each board defines its addresses in `lib/<board>/console.c`. A program includes them with `#include "console.c"` and
`-I lib/<board> -I lib`. `lib/windows` and `lib/linux` expose matching functions so code in `examples/common` builds
across targets: `print`, `println`, `print_int`, `put_char`, `get_char`, `millis`, `file_read`, `file_write`, `args`,
`exit`, `gpio_output`, and `gpio_write`.

The network library in `lib/net.c`, `tcp.c`, and `tls.c` run UDP, TCP, and TLS 1.3 over the console's WiFi connection.

## Running without hardware

The test suite runs board binaries inside instruction-set emulators using Python implementations of the console calls:
`tools/pico_emu.py` for Thumb-1, `tools/esp32_emu.py` for Xtensa, and `tools/riscv_emu.py` for RISC-V.

```sh
bin/cbelle-linux-x64 examples/common/hanoi.c hanoi --target pico --map hanoi.map -I lib/pico -I lib
python3 tools/pico_emu.py hanoi
```
