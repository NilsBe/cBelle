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
| `pico`, `pico2` | RAM image starting at 0x20000000 | Thumb-1 | console functions at fixed addresses |
| `esp32`, `esp32s3` | code in IRAM, data in DRAM | Xtensa (windowed calls) | same as above |
| `esp32c3`, `esp32s31` | single image at 0x40380000 (C3) or 0x2F000000 (S31) | RISC-V (RV32IM) | same as above |

Without a second path argument, output names follow the source file: `hello.c` produces `hello.exe` on Windows, and
`hello` on Linux, macOS, and boards.

## Memory model: 32-bit `int` and pointers across targets

`int` and pointers are 32 bits wide on every target. On 64-bit targets, this holds because the image, static data, and
heap stay below 2 GB:

- **Windows x64 and ARM64:** The EXE omits the large-address-aware flag, keeping the program, stack, and heap under 2
  GB. Map addresses are offsets from the EXE start because Windows can load the image at a varying base.
- **Linux x64 and ARM64:** The image loads at fixed address 0x400000. Startup calls `mallopt(M_MMAP_MAX, 0)` so `malloc`
  allocates from the heap after the image, staying below 2 GB with about 1 GB of space. Stack and libc addresses sit
  above 4 GB, and cBelle never takes the address of a local. libc calls returning pointers into library storage or the
  stack (such as `getenv` or `strerror`) do not fit this layout.
- **macOS on Intel:** The image loads at fixed address 0x400000 with a 4 MB `__PAGEZERO` and without PIE, so macOS
  leaves it there. libSystem routines like `malloc`, `fopen`, and `getenv` return pointers above 4 GB and do not fit.
  cBelle maps memory at a fixed address below 2 GB via `mmap`, and `lib/macos` console helpers avoid those routines.

`long long` and `unsigned long long` (64-bit) work on the five 64-bit targets because registers hold 64-bit values
directly. Values sign-extend when a system call expects 64 bits.

## Windows

- A bodyless function declaration imports from `kernel32.dll` (`stdcall`), or from the DLL set by the preceding
  `#pragma import <file>`. Adding `cdecl` makes the caller clean up the stack, as used with `msvcrt.dll` for `printf`,
  `sprintf`, and similar calls; variadic `...` is allowed only there.
- Callback functions invoked by Windows, such as window procedures, use `__stdcall`:
  `int __stdcall WndProc(unsigned hwnd, unsigned message, unsigned wparam, unsigned lparam)`. Using the function name
  alone gives its address.
- `#pragma subsystem windows` selects the Windows GUI subsystem so Windows starts the program without a console window.
- `windows-arm` runs on Windows 10 on ARM; Windows 11 from 24H2 onward drops 32-bit ARM execution. Base relocations
  cover every code word holding an address so the loader can relocate the binary.

## Linux

- Bodyless function declarations import from `libc.so.6`, or from another shared object given by
  `#pragma import libm.so.6`. Calls follow libc conventions, including variadic calls like `printf`.
- Startup calls libc `exit` on return so buffered `printf` output reaches files and pipes.
- `linux-x86` requires a 32-bit libc on 64-bit Linux hosts (`libc6:i386` on Debian and Ubuntu). `linux-arm` runs on
  Raspberry Pi models starting from Pi Zero, switching from ARM mode to Thumb at the entry point.
- cBelle runs on Linux too: the repository includes `bin/cbelle` for Linux x64, and `cbelle.c` compiles itself for the
  other three Linux targets as well (for example `cbelle cbelle.c cbelle_arm --target linux-arm`).

## macOS

- `macos-x64` emits a Mach-O for x86_64 macOS. It runs on Intel Macs and, under Rosetta 2, on Apple Silicon; tested on
  macOS 15 (Intel) and macOS 26 (Apple Silicon). dyld links it against
  `/usr/lib/libSystem.B.dylib` or another library set with `#pragma import /usr/lib/libz.dylib`. Calls use System V x64
  conventions just like `linux-x64`. Intel binaries do not need a code signature.
- Pass `-I lib/macos -I lib` to use Linux-style console helpers with macOS definitions. Command-line arguments come from
  `sysctl` (`KERN_PROCARGS2`) because `argv` sits above 4 GB.
- cBelle compiles itself on macOS: `cbelle cbelle.c cbelle_mac --target macos-x64` produces a self-compiling cBelle
  binary with identical bytes, and `tests/check_macos.sh` tests it on macOS using a clang bootstrap. On Apple Silicon
the bootstrap builds with the native clang, and the programs for `macos-x64` run under Rosetta 2.
- No native target for Apple Silicon: an arm64 process must leave its bottom 4 GB unused (macOS kills a program with
  a smaller `__PAGEZERO`), so the 32-bit pointers of cBelle cannot reach it. Rosetta 2 has no such rule. Debugging
  on macOS is not there yet either.

## Boards

Boards have no operating system or DLLs. Programs run on the [Asmonite](https://github.com/NilsBe/asmonite) console on
the board and call console routines at fixed addresses declared with `#pragma at`. See [boards](boards.md).

## Shared code across targets

| Back end | Targets |
|---|---|
| x86 | `windows-x86`, `linux-x86` |
| x64 (x86 encodings where byte meaning matches) | `windows-x64`, `linux-x64`, `macos-x64` |
| Thumb | `pico`, `pico2` (Thumb-1); `windows-arm`, `linux-arm` (with Thumb-2 branches and calls) |
| A64 | `windows-arm64`, `linux-arm64` |
| Xtensa | `esp32`, `esp32s3` |
| RISC-V | `esp32c3`, `esp32s31` |
