# Targets

`--target <name>` selects the target system, or a source file can set it with `#pragma target <name>` before its first
`#ifdef`. When neither is specified, cBelle targets Windows x86.

| Target | Output | Instruction set | System calls |
|---|---|---|---|
| `windows-x86` (default) | EXE (PE, 32-bit), console or GUI subsystem | x86 | stdcall; `cdecl` with `#pragma import <dll> cdecl` |
| `windows-x64` | EXE (PE32+) | x64 | rcx, rdx, r8, r9, 32-byte shadow space |
| `windows-arm` | EXE (PE32, ARMNT) | Thumb, every branch `b.w` | r0 .. r3, rest on stack |
| `windows-arm64` | EXE (PE32+) | A64 | x0 .. x7 |
| `linux-x86` | ELF (32-bit), dynamically linked to libc | x86 | cdecl, 16-byte aligned `esp` |
| `linux-x64` | ELF (64-bit), dynamically linked to libc | x64 | System V: rdi, rsi, rdx, rcx, r8, r9, `al` = 0 |
| `linux-arm` | ELF (armhf), dynamically linked to libc | Thumb, every branch `bl` | r0 .. r3 (AAPCS) |
| `linux-arm64` | ELF (64-bit), dynamically linked to libc | A64 | x0 .. x7 (AAPCS64) |
| `macos-x64` | Mach-O (64-bit), dynamically linked to libSystem | x64 | System V, matching `linux-x64` |
| `macos-arm64` | Mach-O (64-bit, PIE), dynamically linked to libSystem; needs `codesign -s -` | A64 | x0 .. x7; variadic arguments on the stack (Apple) |
| `pico`, `pico2` | RAM image starting at 0x20000000 | Thumb-1 | console functions at fixed addresses |
| `esp32`, `esp32s3` | code in IRAM, data in DRAM | Xtensa (windowed calls) | same as above |
| `esp32c3`, `esp32s31` | single image at 0x40380000 (C3) or 0x2F000000 (S31) | RISC-V (RV32IM) | same as above |
| `wasm32-wasi` | WebAssembly module (`.wasm`) for WASI | wasm32 | imports of `wasi_snapshot_preview1` |

Without a second path argument, output names follow the source file: `hello.c` produces `hello.exe` on Windows, and
`hello` on Linux, macOS, and boards, `hello.wasm` for WebAssembly.

## Memory model: 32-bit `int` and pointers across targets

`int` and pointers are 32 bits wide on every target. On 64-bit targets, this holds because the image, static data, and
heap stay below 2 GB, or, on Apple Silicon, within 1.5 GB of the start of the program:

- **Windows x64 and ARM64:** The EXE omits the large-address-aware flag, keeping the program, stack, and heap under 2
  GB. Map addresses are offsets from the EXE start because Windows can load the image at a varying base.
- **Linux x64 and ARM64:** The image loads at fixed address 0x400000. Startup calls `mallopt(M_MMAP_MAX, 0)` so `malloc`
  allocates from the heap after the image, staying below 2 GB with about 1 GB of space. The stack the system gives and
  the libc sit above 4 GB, so the start of the program moves `rsp`/`sp` onto a stack of its own: 8 MB inside the image
  between the code and the data (a separate `PT_LOAD`, on macOS the segment `__STACK`), below 2 GB on Linux and on Intel
  Macs and within reach of `x28` on Apple Silicon. The code lies right below it and takes no write, so a stack overflow
  faults instead of overwriting data. libc calls returning pointers into library storage or the system's stack (such as
  `getenv` or `strerror`) do not fit this layout.
- **macOS on Intel:** The image loads at fixed address 0x400000 with a 4 MB `__PAGEZERO` and without PIE, so macOS
  leaves it there. libSystem routines like `malloc`, `fopen`, and `getenv` return pointers above 4 GB and do not fit.
  cBelle maps memory at a fixed address below 2 GB via `mmap`, and `lib/macos` console helpers avoid those routines.
- **macOS on Apple Silicon:** macOS keeps the bottom 4 GB of an arm64 process free (a `__PAGEZERO` of 4 GB) and loads
  the program at a random address (PIE). There a pointer is a 32-bit offset from the start of the program, which
  register `x28` holds: an access through a pointer is `x28` + offset (`ldr w0, [x28, w1, uxtw]`, one instruction), `&g`
  and a string are their address minus `x28`, a pointer passed to a libSystem function becomes its address (`NULL` stays
  `NULL`), and a pointer it returns becomes an offset again. The heap is the zero-fill segment `__HEAP` of the program,
  from 256 MB to 1.5 GB above its start, clear of the shared cache of macOS about 2 GB above it. The stack is the
  segment `__STACK` of the program (see above), so `&x` of a local, local arrays and structs work as on the other
  targets. As on Intel, libSystem routines that return pointers of their own (`malloc`, `fopen`, `getenv`) do not fit.

`#include "malloc.c"` with `-I lib/<system> -I lib` gives `malloc`, `calloc`, `realloc`, and `free` on every system with
the same source: on Windows and Linux those of the C library (their blocks lie below 2 GB there), on macOS those of
`lib/macos/malloc.c`, which takes its blocks from a heap of the program (from 256 MB on; on Apple Silicon the segment
`__HEAP`). `long long` and `unsigned long long` (64-bit), `float` and `double` work on the six 64-bit targets, where a
register holds 64 bits, on `windows-x86` and `linux-x86` (a `long long` in the register pair `edx:eax`, floating
point in SSE2) and on `wasm32-wasi` (the same pair as `$a` and the global `$hi`, `i64`, `f32` and `f64` for each
operation); ARM32 and the boards do not have them yet. Values sign-extend when a system call expects 64 bits.

## Windows

- A bodyless function declaration imports from `kernel32.dll` (`stdcall`), or from the DLL set by the preceding
  `#pragma import <file>`. Adding `cdecl` makes the caller clean up the stack, as used with `msvcrt.dll` for `printf`,
  `sprintf`, and similar calls; variadic `...` is allowed only there.
- Callback functions invoked by Windows, such as window procedures, use `__stdcall`:
  `int __stdcall WndProc(unsigned hwnd, unsigned message, unsigned wparam, unsigned lparam)`. Using the function name
  alone gives its address.
- `#pragma subsystem windows` selects the Windows GUI subsystem so Windows starts the program without a console window.
  `<windows.h>` has the types, structures and A functions for a window program in the usual style (`WinMain`,
  `WndProc`); `#pragma resource icon "app.ico"` and `#pragma resource manifest` put an icon and a manifest into a
  section `.rsrc`. See [language](language.md).
- All four Windows targets: `#pragma dll` (or `--dll`) writes a DLL instead of an EXE; `#pragma export` above an
  `__stdcall` function exports it. Preferred base 0x10000000; x86 and ARM32 with base relocations, x64 and ARM64
  PC-relative and below 2 GB only (ARM64: base 0x180000000 with dynamic base, as Windows requires) (as are the pointers
  the caller passes).
- `windows-arm` runs on Windows 10 on ARM; Windows 11 from 24H2 onward drops 32-bit ARM execution. Base relocations
  cover every code word holding an address so the loader can relocate the binary.

## Linux

- Bodyless function declarations import from `libc.so.6`, or from another shared object given by
  `#pragma import libm.so.6`. Calls follow libc conventions, including variadic calls like `printf`.
- Startup calls libc `exit` on return so buffered `printf` output reaches files and pipes.
- `linux-x86` requires a 32-bit libc on 64-bit Linux hosts (`libc6:i386` on Debian and Ubuntu). `linux-arm` runs on
  Raspberry Pi models starting from Pi Zero, switching from ARM mode to Thumb at the entry point.
- cBelle runs on Linux too: the repository includes `bin/cbelle-linux-x64`, and `cbelle.c` compiles itself for the
  other three Linux targets as well (for example `cbelle cbelle.c cbelle_arm --target linux-arm`).

## macOS

- `macos-x64` emits a Mach-O for x86_64 macOS: for Intel Macs, and under Rosetta 2 on Apple Silicon (Apple ends
  Rosetta after macOS 27). `macos-arm64` emits a Mach-O for Apple Silicon that runs natively. Both are tested on
  macOS 15 (Intel) and macOS 26 (Apple Silicon). dyld links them against `/usr/lib/libSystem.B.dylib` or another
  library set with `#pragma import /usr/lib/libz.dylib`. `macos-x64` calls as `linux-x64` does (System V);
  `macos-arm64` calls as `linux-arm64` does (x0 .. x7), except that the arguments behind `...` of a function such as
  `printf` go on the stack, 8 bytes each, as Apple wants it.
- Intel binaries need no code signature. macOS starts an arm64 binary only when it is signed; cBelle writes it
  unsigned, with room for the signature, and `codesign -s - <program>` adds an ad-hoc signature (the same bytes for the
  same file and the same `-i` name).
- Pass `-I lib/macos -I lib` to use Linux-style console helpers with macOS definitions. Command-line arguments come from
  `sysctl` (`KERN_PROCARGS2`) because `argv` sits above 4 GB.
- cBelle compiles itself on macOS: `cbelle cbelle.c cbelle_mac --target macos-arm64` (or `macos-x64`) produces a
  self-compiling cBelle binary with identical bytes, and `tests/check_macos.sh` tests it on the Mac using a clang
  bootstrap: on Apple Silicon for `macos-arm64` natively, and for `macos-x64` too if Rosetta 2 is installed.
- Debugging on macOS is not there yet.

## WebAssembly

- `wasm32-wasi` emits a WebAssembly module that runs under WASI: in Node (`node tests/wasm_run.mjs hello.wasm`), in
  wasmtime, or in a browser with a WASI layer. Node 22 or later: the WASI of Node 20 aborts when a program grows its
  memory. Bodyless function declarations are imports of `wasi_snapshot_preview1` (or of the module named by
  `#pragma import <module>`), with their parameters as `i32`; the 64-bit parameters of WASI (`fd_seek`, `path_open`,
  `clock_time_get`, ...) are known by name and widened. Variadic `...` is not possible there.
- `-I lib/wasi -I lib` gives the console helpers: `print`, `put_char`, `get_char`, `args`, `millis`, the files
  (`file_read`, `file_write`, `file_size`, in the folder the runtime gives as fd 3, in Node the current folder) and
  `exit`; `#include "malloc.c"` gives `malloc` and `free`, which grow the memory with `memory.grow`. The builtins
  `wasm_memory_size()` and `wasm_memory_grow(pages)` are those two instructions.
- cBelle itself as a module: `bin/cbelle.wasm` (its system layer `OVER_WASI` in `cbelle.c`) translates `cbelle.c` in
  Node into the same bytes as `cbelle.exe` (`node tests/wasm_run.mjs bin/cbelle.wasm cbelle.c c.exe`), also into
  itself; `check.cmd` and `check.sh` check both fixed points.
- [web/](../web/) is the page with the compiler in the browser: `python web/build.py` writes `web/out/`, a static page
  (cbelle.wasm, the library of every system, examples, its own WASI over a file system in memory, a worker); served
  from any web server (`python -m http.server --directory web/out`). A program for WebAssembly runs in the page; for
  every other target the page offers the program (and its map) to download. The example `cbelle.c` is the compiler
  itself: in the browser it translates into the same bytes as the files of `bin/`. Tested in Chrome, Edge and Firefox
  (`web/test_browser.mjs`), the WASI of the page in Node with `web/test_web.mjs` (also `hello.c` for every target).
- **Onto a board from the page** (Chrome and Edge on a desktop: Web Serial): for a board as the target the page
  connects to the USB port of the board, puts the program into its RAM or its flash and shows what the board writes
  (a line typed there goes to the board), and Prepare Board writes the console of Asmonite onto it (the ESP32 family
  over its boot ROM, the Picos as a UF2 file onto the drive of their USB boot, which the user chooses on the page).
  That is the work of `cbrun`: `cbrun/cbrun.c` translated for `wasm32-wasi` as `cbrun.wasm`, its port the imports
  `serial_*` (`#pragma import serial`), which `web/serial.mjs` serves with Web Serial; JSPI (`WebAssembly.Suspending`,
  `WebAssembly.promising`) lets the C of cbrun wait for the port. `web/test_board.mjs` checks the page in Chrome or
  Edge with a console made in JavaScript in place of the port; `check.sh` runs `cbrun.wasm` in Node
  (`cbrun/wasm_host.mjs`) against `fake_console.py` and `fake_rom.py`. Firefox and Safari have no Web Serial: there
  the page offers the download as before.
- The code keeps the model of x86: the value of an expression in a local, the operands that wait and the arguments of a
  call on a stack in the linear memory, each function of the program of type `() -> i32`. WebAssembly has no free
  jumps, so each function is a loop around one block per label with a `br_table` at its start: a jump sets the number
  of its label and branches back to the loop. The data starts at address 1024, the stack (1 MB) above it.
- The plan: [plan_wasm.md](../plan_wasm.md) (stages 1 to 4 done; stage 5, structured blocks for speed, later).

## Boards

Boards have no operating system or DLLs. Programs run on the [Asmonite](https://github.com/NilsBe/asmonite) console on
the board and call console routines at fixed addresses declared with `#pragma at`. See [boards](boards.md).

## Shared code across targets

| Back end | Targets |
|---|---|
| x86 | `windows-x86`, `linux-x86` |
| x64 (x86 encodings where byte meaning matches) | `windows-x64`, `linux-x64`, `macos-x64` |
| Thumb | `pico`, `pico2` (Thumb-1); `windows-arm`, `linux-arm` (with Thumb-2 branches and calls) |
| A64 | `windows-arm64`, `linux-arm64`, `macos-arm64` |
| Xtensa | `esp32`, `esp32s3` |
| RISC-V | `esp32c3`, `esp32s31` |
| WebAssembly | `wasm32-wasi` |
