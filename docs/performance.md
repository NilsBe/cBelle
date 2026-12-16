# Performance

cBelle has no optimizer. It emits code for each expression as it parses it: results in a register, waiting operands on
the stack, and short forms when an operand is a literal or variable. Generated code runs at roughly the speed of
unoptimized gcc and clang (`-O0`) and tcc, while `gcc -O2` and `clang -O2` run two to eight times faster. Compilation is
fast because cBelle reads each function once and emits machine code directly without a syntax tree, separate assembler,
or separate linker.

## Benchmarks

Linux x64 (WSL on a Windows laptop), gcc 13.3, clang 18.1, tcc 0.9.27, best of five runs, measured on 2026-12-05
(`bench/RESULTS.md`). The timed cBelle binary is the self-compiled `linux-x64` build of that day.

Run time in ms (lower is faster):

| Program | Workload | cBelle | gcc -O0 | gcc -O2 | clang -O0 | clang -O2 | tcc |
|---|---|---|---|---|---|---|---|
| `fib` | calls: fib(35), 30 million times | 59 | 64 | 21 | 55 | 31 | 77 |
| `crc32` | bits: bitwise CRC-32 of 2 MB | 106 | 113 | 22 | 100 | 17 | 116 |
| `sort` | arrays: quicksort of 1,000,000 numbers | 143 | 141 | 74 | 133 | 76 | 144 |
| `sieve` | bytes: primes below 4 million, 5 passes | 244 | 215 | 82 | 208 | 82 | 229 |
| `nqueens` | recursion with loops: 12 queens | 261 | 211 | 108 | 212 | 96 | 233 |
| `matrix` | multiplications: two 300 x 300 matrices | 74 | 62 | 9 | 63 | 16 | 70 |
| `sha` | 32-bit arithmetic: SHA-256 of 8 MB | 192 | 108 | 44 | 124 | 50 | 151 |

Compile time in ms, from source to executable:

| Source | cBelle | gcc -O0 | gcc -O2 | clang -O0 | clang -O2 | tcc |
|---|---|---|---|---|---|---|
| one benchmark program above (30 to 300 lines) | 3 to 12 | 126 to 164 | 128 to 316 | 105 to 123 | 107 to 237 | 5 to 7 |
| `cbelle.c` of that day (7,943 lines) | 102 | 590 | 3838 | 372 | 4112 | 30 |

For the `cbelle.c` build below, the compiler footprint is what each tool needs to turn a C file into an executable. The
first row lists the size of the cBelle binary produced from `cbelle.c`, and the second lists the compiler's own
footprint. gcc emits assembly and invokes `as` and `ld` via `cc1` and `collect2`. clang loads LLVM libraries and invokes
`ld`. tcc and cBelle write executables directly. Shared libc size is excluded for all of them.

|  | cBelle | gcc -O0 | gcc -O2 | clang -O0 | clang -O2 | tcc |
|---|---|---|---|---|---|---|
| cBelle binary built from `cbelle.c` | 161 KB | 176 KB | 213 KB | 176 KB | 296 KB | 177 KB |
| compiler footprint | 161 KB | 34.0 MB | 34.0 MB | 189.5 MB | 189.5 MB | 282 KB |

Output binary sizes: cBelle uses 12,699 bytes (or 16,795 bytes for `sha`); gcc and clang range from 16,000 to 21,000
bytes; tcc ranges from 3,100 to 10,000 bytes. cBelle places code and data in 4 KB pages and links no custom C runtime,
only the libc functions it calls.

## A larger program: tcc 0.9.24

cBelle translates the source of tcc 0.9.24 (`tcc.c` with everything it includes, 31,314 lines after `gcc -E`; only
`#pragma pack` removed and four casts to `signed char` added, since `char` has no sign in cBelle). The tcc it makes
writes the same object files as a tcc built by gcc, except one byte of a `long double` constant. Best of five runs on
2026-12-14, on a Windows laptop (gcc and the tcc built by gcc in WSL):

| Compiler | What | Time |
|---|---|---|
| cBelle | `tcc.c` into `tcc.exe` (`windows-x86`, a finished program) | 0.52 s |
| clang 23.1 -O0 / -O2 (i686) | `tcc.c` into an object file only | 0.49 s / 2.85 s |
| gcc 13.3 -O0 / -O2 (`-m32`) | `tcc.c` into an object file only | 0.66 s / 4.39 s |
| tcc built by gcc -O0 / -O2 | `tcc -c tcc.c` | 0.038 s / 0.022 s |
| tcc built by cBelle | `tcc -c tcc.c` | 0.078 s |

## Where time goes

- **Short-lived register values.** Locals stay in their frame slots and reload on each access; `sha` and `matrix` hit
  this often.
- **No common subexpression elimination or loop hoisting.** Expressions like `a[i * N + k]` recompute on every
  iteration.
- **Low call overhead.** Small frames and minimal register saves keep call-heavy code like `fib` faster than gcc -O0 and
  tcc, and close to clang -O0.

## Re-running benchmarks

```sh
cd bench
python3 bench.py --runs 5
```

`bench.py` compiles cBelle for `linux-x64` from source using gcc and then via self-compilation. It builds each benchmark
with every compiler, verifies identical output across them, and prints Markdown tables. It requires gcc and tcc, and
benchmarks clang when installed.
