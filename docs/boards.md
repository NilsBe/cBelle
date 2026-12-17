# Boards

cBelle builds programs for microcontroller boards of three architectures: Xtensa (ESP32, ESP32-S3), RISC-V (ESP32-C3,
ESP32-S31) and Arm Cortex-M (Raspberry Pi Pico, Pico 2); many current boards use these chips. These boards have no
operating system and no DLLs. A compiled program runs
on the **console of [Asmonite](https://github.com/NilsBe/asmonite)**, a shell stored in the board's flash with file
access, WiFi, and a debug monitor. The console loads the program into RAM, calls it, and regains control when it exits.

## Getting a program onto a board

1. Flash the console onto the board once: `cbrun prepare <port> <board>` (see [cbrun](#cbrun)) on Windows, Linux and
   macOS, or *Prepare Board* in Asmonite. Neither needs external tools.
2. Compile the program for the board: `cbelle blink.c blink --map blink.map --target pico -I lib/pico -I lib`. This
   produces a RAM image: at 0x20000000 on the Picos, at 0x40080000 in ESP32 IRAM, at 0x40380000 on the C3 and at
   0x2F000000 on the S31, plus a map file when `--map` is passed.
3. Upload the image and run it: `cbrun <port> blink` (into the RAM) or `cbrun <port> blink --boot` (into the flash,
   started after every reset), or run (F9) in Asmonite. A program stored in the board's filesystem runs like a
   command when its name is typed in the console. With the map file, Asmonite debugs the C source with breakpoints,
   single-stepping, and variable inspection.

## cbrun

`cbrun/cbrun.c` is the uploader, written in the C of cBelle; cbelle translates it for each system (Windows, Linux
x86, x64, ARM and ARM64, macOS on Intel and Apple Silicon). It talks to the console over the board's USB port in
packets (a command, the data, a CRC-32): into the RAM and start, a file into the flash, the program after a reset.
The head of `cbrun.c` describes the packets.

`cbrun prepare` writes the console from `cbrun/consoles` (the images that Asmonite's *Prepare Board* writes, byte for
byte):

- ESP32, ESP32-S3, ESP32-C3, ESP32-S31: a reset into the download mode of the boot ROM over DTR and RTS, then the
  image into the flash with the commands of the boot ROM (SLIP frames, 115200 baud, no stub). The ESP32 is reset over
  its USB serial chip, the others over their USB JTAG.
- Raspberry Pi Pico, Pico 2: a console already on the board is switched into the USB boot by opening its port at
  1200 baud; a Pico without it is plugged in with BOOTSEL held. The UF2 file goes onto the drive (`RPI-RP2`,
  `RP2350`), found on Windows by its drive letter, on Linux under `/media/<user>/` or `/run/media/<user>/`, on macOS
  under `/Volumes/`. A Pico W also gets the files of its WiFi chip.

Then, over the console: a file system when there is none, and `help.txt`. When packet K says that the board runs the
same console already, nothing is written (`--force` writes it anyway); the files on the board are kept.

`cbrun/fake_console.py`, `fake_rom.py` and `fake_pico.py` play a board on a pseudo terminal (Linux): `tests/check.sh`
runs cbrun against them.

## Console functions

Programs reach console routines at fixed addresses. Placing `#pragma at <address>` above the declaration of a function
without a body pins it to that address:

```c
#pragma at 0x20039E20
void put_char(int c);
```

Each board defines its addresses in `lib/<board>/console_core.c` (as `con_print`, `con_millis` ...). A program
includes them with `#include "console.c"`, which adds the short names below, and
`-I lib/<board> -I lib`. `lib/windows` and `lib/linux` expose matching functions so code in `examples/common` builds
across targets: `print`, `println`, `print_int`, `put_char`, `get_char`, `millis`, `file_read`, `file_write`, `args`,
`exit`, `gpio_output`, and `gpio_write`.

The network library in `lib/net.c`, `tcp.c`, and `tls.c` run UDP, TCP, and TLS 1.3 over the console's WiFi connection.

The headers of `lib/include` work on the boards too, with the console in place of an operating system: `printf`,
the string functions, `setjmp` and `longjmp` as on the PC; `fopen` gives `NULL`, `open` and the other file functions
of `<unistd.h>` give -1, `time` gives -1, and there is no `malloc`. Not on the boards yet: `long long`, `float` and
`double` (cbelle reports an error), and with them `<math.h>`.

## Running without hardware

The test suite runs board binaries inside instruction-set emulators using Python implementations of the console calls:
`tools/pico_emu.py` for Thumb-1, `tools/esp32_emu.py` for Xtensa, and `tools/riscv_emu.py` for RISC-V.

```sh
bin/cbelle-linux-x64 examples/common/hanoi.c hanoi --target pico --map hanoi.map -I lib/pico -I lib
python3 tools/pico_emu.py hanoi
```
