# Building cBelle

cBelle is written in the C subset it compiles, so it compiles itself. You can start from the prebuilt binaries in the
repository or build from source with another C compiler. Both paths end with identical bytes.

## Using the prebuilt binaries

The `bin/` directory holds precompiled binaries and their maps:

| File | System |
|---|---|
| `cbelle.exe`, `cbelle.map` | Windows (x86; also runs on x64 and Windows on ARM) |
| `cbelle-linux-x64`, `cbelle-linux-x64.map` | Linux x64 |
| `cbelle-macos-x64` | macOS on Intel (also Apple Silicon under Rosetta 2) |
| `cbelle-macos-arm64` | macOS on Apple Silicon, unsigned: `codesign -s - bin/cbelle-macos-arm64` once after the clone |
| `cbelle.wasm` | WebAssembly (WASI), e.g. in Node: `node tests/wasm_run.mjs bin/cbelle.wasm cbelle.c c.exe` |
| `cbelle` | a script for Linux and macOS that starts the file for the system (and signs a copy on Apple Silicon) |

On a Mac, the bootstrap below also produces cBelle for macOS from the source: `macos-x64` on Intel, `macos-arm64` on
Apple Silicon (signed with `codesign -s -`), and it must be the file in `bin/`.

Each binary compiles `cbelle.c` into an exact byte-for-byte copy of itself. `tests/check.cmd` on Windows,
`tests/check.sh` on Linux and `tests/check_macos.sh` on a Mac verify that rebuilding from source matches the shipped
files.

## Using another C compiler

```sh
sh bootstrap/bootstrap.sh gcc        # or clang, tcc, g++, clang++, cc ...  (Linux, macOS)
bootstrap\bootstrap gcc              # Windows: a compiler accepting gcc flags (MinGW, llvm-mingw)
```

The bootstrap script runs in four stages:

| Stage | Action |
|---|---|
| A | The external C compiler builds `cbelle.c` together with `bootstrap/boot.c`, producing a host cBelle binary. |
| B | Stage A compiles `cbelle.c` for the host system (an ELF on Linux), producing a cBelle built by cBelle. |
| C | Stage B compiles `cbelle.c` again. The output bytes must stay unchanged (the fixed point). |
| D | Stages A and B compile `cbelle.c` for Windows x86. Both outputs must match the shipped `bin/cbelle.exe` and `bin/cbelle.map`. |

Stage D lets you verify the shipped binary from source using an external compiler such as gcc, clang, or tcc.

You can run stage A manually in three commands:

```sh
gcc -funsigned-char -fwrapv -Dmain=cbelle_main -c cbelle.c
gcc -c bootstrap/boot.c
gcc -o cbelle_a cbelle.o boot.o
./cbelle_a cbelle.c cbelle --target linux-x64
```

### Compiler requirements

- `-funsigned-char`: `char` is unsigned in cBelle.
- `-fwrapv` where supported: 32-bit `int` arithmetic wraps on overflow, matching cBelle's generated machine code.
- 32-bit `int`. Pointers may be 64 bits wide because cBelle never stores a pointer inside an `int`.
- C99 features such as declarations in `for` loops and `//` comments. `cbelle.c` compiles cleanly under
  `gcc -std=c99 -pedantic -Wall -Wextra`, and compiles as C++ under `g++ -std=c++17 -pedantic -Wall -Wextra` with system
  declarations guarded by `extern "C"` inside `#ifdef __cplusplus` in `cbelle.c` and `boot.c`.

`boot.c` implements the nine `kernel32.dll` functions that `cbelle.c` calls (covering console I/O, files, heap
allocation, command-line arguments, and process exit) on top of the C standard library, using functions such as `fopen`,
`fread`, `fwrite`, and `malloc`. It is not part of the compiler, only of the bootstrap. A cBelle binary built by cBelle
calls Windows APIs directly or calls libc on Linux.

### Tested configurations

| Compiler | System | Result |
|---|---|---|
| gcc 13.3 | Linux x64 | identical bytes (checked on every run of `tests/check.sh`) |
| tcc 0.9.27 | Linux x64 | identical bytes (`tests/check.sh` when tcc is installed) |
| g++ 13.3 (as C++17) | Linux x64 | identical bytes (`tests/check.sh`) |
| Apple clang 17 | macOS 15, Intel | identical bytes; stages B and C output Mach-O (`tests/check_macos.sh`) |
| Apple clang 21 | macOS 26, Apple Silicon | identical bytes; stages B and C output Mach-O for arm64 (`tests/check_macos.sh`) |
| clang (llvm-mingw, x86_64-w64-mingw32) | Windows x64 | identical bytes |
| cBelle itself | Windows x86, x64, ARM32, ARM64; Linux x86, x64, ARM, ARM64; macOS x64, arm64; WebAssembly (Node) | identical bytes |

Compiling `cbelle.c` into an executable took 30 ms with tcc, 102 ms with cBelle, 372 ms with clang -O0, 590 ms with gcc
-O0, and roughly 4 s with gcc or clang -O2, measured on 2026-12-05 with the `cbelle.c` of that day (7,943 lines); see
[performance](performance.md).
