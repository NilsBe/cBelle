# cBelle

**A C compiler in a single file that compiles itself. It builds programs for Windows, Linux, macOS and microcontroller
boards without an assembler or a linker.**

cBelle turns a subset of C directly into a finished executable: an EXE for Windows, an ELF for Linux, a Mach-O for
macOS, a WebAssembly module, or a RAM image for a microcontroller board. The compiler lives in one C file of roughly
17,300 lines, written in the subset it compiles. It serves as the C compiler for
[Asmonite](https://github.com/NilsBe/asmonite) and also runs on its own.

**[Try it in the browser](https://nilsbe.github.io/cBelle/)**: cBelle as WebAssembly translates C in the page and runs
it there, or gives the program for any other target to download; nothing is sent to a server.

[Deutsch](README.de.md)

## Seventeen targets

|  | x86 | x64 | ARM (32 bits) | ARM64 |
|---|---|---|---|---|
| **Windows** (PE) | `windows-x86` | `windows-x64` | `windows-arm` | `windows-arm64` |
| **Linux** (ELF, with libc) | `linux-x86` | `linux-x64` | `linux-arm` | `linux-arm64` |
| **macOS** (Mach-O, with libSystem) |  | `macos-x64` (Intel) |  | `macos-arm64` (Apple Silicon) |

| Boards | Architecture | Targets |
|---|---|---|
| ESP32, ESP32-S3 | Xtensa | `esp32`, `esp32s3` |
| ESP32-C3, ESP32-S31 | RISC-V (RV32IM) | `esp32c3`, `esp32s31` |
| Raspberry Pi Pico, Pico 2 | Arm Cortex-M (Thumb-1) | `pico`, `pico2` |

WebAssembly: `wasm32-wasi`, a `.wasm` module for WASI (Node, wasmtime, the browser).

A program for a board runs on the Asmonite console on that board. See [boards](docs/boards.md) for board setup, and
[targets](docs/targets.md) for calling conventions and memory layouts. macOS starts a program for Apple Silicon
only when it is signed: `codesign -s - hanoi` gives it the ad-hoc signature it needs.

## Quick start

```sh
bin\cbelle.exe examples/common/hanoi.c hanoi.exe -I lib/windows -I lib                        # Windows
bin/cbelle-linux-x64 examples/common/hanoi.c hanoi --target linux-x64 -I lib/linux -I lib     # Linux
bin/cbelle-macos-x64 examples/common/hanoi.c hanoi --target macos-x64 -I lib/macos -I lib     # macOS on Intel
bin/cbelle-macos-arm64 examples/common/hanoi.c hanoi --target macos-arm64 -I lib/macos -I lib # Apple Silicon
bin/cbelle-linux-x64 examples/common/hanoi.c hanoi --target pico -I lib/pico -I lib           # a board
```

Each of them translates for every target: a program for a board, for Windows or for macOS can be made on Linux too.

Run `cbelle --help` to see all options, and `cbelle --version` for the version. Passing `--map` writes a debugger map
with lines, functions, and variables.

## Clone or download

A clone of the repository holds cBelle ready to run in `bin/`; each release on GitHub has the same programs as single
files with their SHA-256 sums, for use without git:

| File | System |
|---|---|
| `bin/cbelle.exe` | Windows x86 (also runs on Windows x64 and Windows on ARM) |
| `bin/cbelle-linux-x64` | Linux x64 |
| `bin/cbelle-macos-x64` | macOS on Intel, and on Apple Silicon under Rosetta 2 |
| `bin/cbelle-macos-arm64` | macOS on Apple Silicon |
| `bin/cbelle.wasm` | WebAssembly (WASI), e.g. in Node: `node tests/wasm_run.mjs bin/cbelle.wasm cbelle.c c.exe`; the compiler of the page in `web/` |

On Apple Silicon, sign the program once after the clone: `codesign -s - bin/cbelle-macos-arm64`. The files in `bin/`
stay unsigned because the checks compare them byte for byte with what `cbelle.c` compiles to; the one in the release
is signed already. A file downloaded with a browser is quarantined on macOS: `xattr -d com.apple.quarantine <file>`.
Without git (a ZIP of the repository) the files lose their executable bit: `chmod +x bin/cbelle-*`.

### In VS Code

Clone the repository in VS Code (or open the folder of a clone) and trust the folder. Then:

- **Ctrl+Shift+B** (Cmd+Shift+B on a Mac) translates the open C file for this system into `out/` and runs it there in
  the terminal of the task. An error of cbelle shows up in the Problems view, and a click leads to its line.
- **Terminal > Run Task... > cBelle: run an example** offers the examples of `examples/common` to choose from.
- In the terminal of VS Code, `cbelle` is the compiler in `bin/` (`.vscode/settings.json` puts `bin/` in front of the
  PATH, for this folder only; nothing is installed). On Linux and macOS, `bin/cbelle` is a small script that starts the
  file for the system and, on Apple Silicon, signs a copy of it the first time.

The tasks are in `.vscode/tasks.json`; they call `.vscode/run.cmd` (Windows) or `.vscode/run.sh` (Linux, macOS),
which also work without VS Code: `sh .vscode/run.sh examples/common/hanoi.c`. The tasks run a program without a
debugger; debugging in VS Code (breakpoints and steps in the C source) is the work of the cBelle extension
(`NilsBelde.cbelle` in the Visual Studio Marketplace and in Open VSX), which reads the map that `--map` writes.

## On a board: cbrun

`cbrun` (in [`cbrun/`](cbrun)) brings a program onto a board over the board's USB port and starts it, on Windows,
Linux and macOS. It is written in the C of cBelle and translated by cbelle; no other tool is needed.

```sh
bin/cbelle-linux-x64 cbrun/cbrun.c cbrun/cbrun --target linux-x64 -I lib/linux -I lib     # cbrun itself, once
cbrun/cbrun prepare /dev/ttyUSB0 esp32                                                      # once per board
bin/cbelle-linux-x64 examples/common/blink.c blink --map blink.map --target esp32 -I lib/esp32 -I lib
cbrun/cbrun /dev/ttyUSB0 blink           # into the RAM and started; the output of the board follows
cbrun/cbrun /dev/ttyUSB0 blink --boot    # into the flash: the program starts after every reset
```

`cbrun prepare` writes the Asmonite console to the board (`esp32`, `esp32s3`, `esp32c3`, `esp32s31`, `pico`, `pico2`):
the ESP boards through their boot ROM, the Picos as a UF2 file onto the drive of their USB boot. The console provides
`print`, `millis`, the pins, files and WiFi. A board that runs the current console keeps it and its files. A Pico
without the console is plugged in with BOOTSEL held.

On Windows the port is `COM14` or similar and cbrun is built with `bin\cbelle.exe cbrun/cbrun.c cbrun/cbrun.exe
-I lib/windows -I lib`. On macOS cbrun is built with `--target macos-x64` or `macos-arm64` and `-I lib/macos`, and on
Apple Silicon signed with `codesign -s - cbrun/cbrun`; the program that runs it (Terminal, VS Code) needs access to
removable volumes for the Picos, which macOS asks for once.

## One readable file

`cbelle.c` is split into four groups. Each section in them starts with a heading that says what it contains:

| Group | Role |
|---|---|
| **Front end** | Lexer with `#include`, `#define`, `#ifdef`, `#if`, and `#pragma`; first pass collects declarations |
| **Code generation** | One back end per architecture: Thumb, Xtensa, RISC-V, WebAssembly, A64, x64; x86 lives in the operations the parser calls |
| **Parser** | Second pass: reads each function and emits machine code immediately without building a syntax tree |
| **Output** | File writers for PE (also DLLs), ELF, Mach-O, board images and WebAssembly modules, plus the debugger map |

There is no optimizer and no intermediate representation. Expressions leave results in a register, and pending operands
go onto the stack. Details are in [internals](docs/internals.md).

## Self-hosting

Whichever system it runs on, cBelle compiles `cbelle.c` into the same bytes. The repository includes prebuilt starting
binaries in `bin/` for Windows, Linux x64 and macOS (see above). Any C compiler can build cBelle from source
instead, producing the exact same files:

```sh
sh bootstrap/bootstrap.sh gcc      # or clang, tcc, g++ ... (Windows: bootstrap\bootstrap gcc)
```

Builds using gcc, clang, tcc, and g++ (as C++) all produce identical bytes. The bootstrap process and compiler
requirements are covered in [bootstrap](docs/bootstrap.md).

## Speed

Linux x64, best of five runs, measured on 2026-12-05, lower is faster:

|  | cBelle | gcc -O0 | gcc -O2 | clang -O0 | clang -O2 | tcc |
|---|---|---|---|---|---|---|
| fib(35), run time | 59 ms | 64 ms | 21 ms | 55 ms | 31 ms | 77 ms |
| quicksort of 1,000,000 ints | 143 ms | 141 ms | 74 ms | 133 ms | 76 ms | 144 ms |
| SHA-256 of 8 MB | 192 ms | 108 ms | 44 ms | 124 ms | 50 ms | 151 ms |

The generated code runs at roughly the speed of unoptimized gcc and clang, and of tcc.

The compilers themselves, with the `cbelle.c` of that day (7,943 lines) as the input program:

|  | cBelle | gcc -O0 | gcc -O2 | clang -O0 | clang -O2 | tcc |
|---|---|---|---|---|---|---|
| compile time | 102 ms | 590 ms | 3838 ms | 372 ms | 4112 ms | 30 ms |
| size of the program it makes | 161 KB | 176 KB | 213 KB | 176 KB | 296 KB | 177 KB |
| size of the compiler, with assembler and linker | 161 KB | 34.0 MB | 34.0 MB | 189.5 MB | 189.5 MB | 282 KB |

Measurements use gcc 13.3, clang 18.1, and tcc 0.9.27. See [performance](docs/performance.md) for all seven benchmarks
and instructions on how to run them.

## Language

cBelle supports a subset of C99 with 32-bit `int` and pointers: `int`, `unsigned`, `char`, `signed char`, `short`,
pointers (also `void *`), `struct` and `union` (with values in `{ }`, as values, nested, with bit fields), `typedef`,
`enum`, arrays of one and more dimensions, pointers to functions, and on x86, x64, ARM64 and WebAssembly `long long`,
`float` and `double` (SSE2 or the FP registers; `long double` is a `double`, as in Microsoft C). The preprocessor has
`#include`, `#define` with and without parameters, `#undef`, `#if`, `#ifdef` and `#error`; the statements and operators
are those of C, `goto` and `setjmp`/`longjmp` included. Functions with `...` read their arguments with `<stdarg.h>`. The
headers in [`lib/include`](lib/include) (`stdio.h` with `FILE`, `stdlib.h`, `string.h`, `ctype.h`, `stdint.h`,
`errno.h`, `unistd.h`, `time.h`, `setjmp.h`, `math.h`, `signal.h`, `windows.h` and more) have their functions written in
cBelle and the same on every target (`printf` with `%f` and `%g` as glibc, `strtod`), or take them from the C library of
the system (`math.h`, `signal.h`). Every cBelle program matches standard C semantics with unsigned `char` (equivalent to
`-funsigned-char`). Numbers mix as in C, with a warning where the result may surprise: `int` with `unsigned` at `<`,
`/`, `%`, a `long long` or a `double` stored into an `int`. Some rules are stricter than C: pointer arithmetic is
written `p + n`, for instance, not `n + p`. On ARM32 and the boards `long long` and floating point are not
there yet. cBelle translates the source of the C compiler tcc 0.9.24 (with two small changes), and that tcc works like
one built by gcc ([performance](docs/performance.md)). See [language](docs/language.md) for the full specification.

## Examples

[`examples/`](examples) contains Towers of Hanoi, quicksort, n queens, Game of Life, fixed-point Mandelbrot, exact
digits of 100!, lists, trees, a hash table, base64, an RPN calculator, a Brainfuck interpreter, and a sudoku solver,
plus programs for Linux and Windows, and a DLL for all four Windows targets (`#pragma dll`, `#pragma export`) called
from cBelle and from Delphi 7 ([`examples/dll`](examples/dll)). `tests/examples_check.py` runs each example on every
back end, using emulators for ARM64 and the boards, and checks its output against gcc.

## Tests

`tests/check.sh` on Linux, `tests/check.cmd` on Windows, and `tests/check_macos.sh` on a Mac build cBelle and
verify that it compiles itself into the shipped binaries. They run the test suite (most programs compared with the
output of gcc), 366 negative tests (each with its expected error message; `check.cmd`), and rebuild cBelle with
installed C compilers. GitHub Actions runs these checks on every
commit.

## License

MIT, see [LICENSE](LICENSE). The consoles in `cbrun/consoles` are under the MIT license too
([cbrun/consoles/LICENSE](cbrun/consoles/LICENSE)); the files of the WiFi chip of the Pico W in
`cbrun/consoles/infineon` are under the Infineon Permissive Binary License.
