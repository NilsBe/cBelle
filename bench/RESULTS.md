# Speed matrix

Measured 2026-12-05 with `python3 bench.py --runs 5` (in WSL on a Windows laptop).

Measured with cbelle (linux-x64, made by itself), gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0, Ubuntu clang version 18.1.3 (1ubuntu1) and tcc version 0.9.27 (x86_64 Linux) on Linux x64; the best of 5 runs.

Run time in ms (smaller is faster):

| program | cbelle | gcc -O0 | gcc -O2 | clang -O0 | clang -O2 | tcc |
|---|---:|---:|---:|---:|---:|---:|
| crc32 | 106 | 113 | 22 | 100 | 17 | 116 |
| fib | 59 | 64 | 21 | 55 | 31 | 77 |
| matrix | 74 | 62 | 9 | 63 | 16 | 70 |
| nqueens | 261 | 211 | 108 | 212 | 96 | 233 |
| sha | 192 | 108 | 44 | 124 | 50 | 151 |
| sieve | 244 | 215 | 82 | 208 | 82 | 229 |
| sort | 143 | 141 | 74 | 133 | 76 | 144 |

Size of the program in bytes:

| program | cbelle | gcc -O0 | gcc -O2 | clang -O0 | clang -O2 | tcc |
|---|---:|---:|---:|---:|---:|---:|
| crc32 | 12699 | 15984 | 15984 | 16032 | 16032 | 3312 |
| fib | 12699 | 15992 | 15992 | 16040 | 16040 | 3096 |
| matrix | 12699 | 16048 | 16048 | 16096 | 16096 | 3672 |
| nqueens | 12699 | 16120 | 16120 | 16160 | 16160 | 3568 |
| sha | 16795 | 21168 | 21208 | 21176 | 21272 | 10032 |
| sieve | 12699 | 16024 | 16072 | 16072 | 16128 | 3376 |
| sort | 12699 | 16016 | 16016 | 16064 | 16064 | 3696 |

Compile time in ms, from the source to the program:

| source | cbelle | gcc -O0 | gcc -O2 | clang -O0 | clang -O2 | tcc |
|---|---:|---:|---:|---:|---:|---:|
| crc32.c | 3 | 142 | 128 | 107 | 107 | 6 |
| fib.c | 4 | 134 | 169 | 108 | 108 | 5 |
| matrix.c | 4 | 126 | 160 | 108 | 117 | 5 |
| nqueens.c | 5 | 143 | 157 | 106 | 118 | 5 |
| sha.c | 12 | 164 | 316 | 123 | 237 | 7 |
| sieve.c | 4 | 143 | 150 | 109 | 122 | 5 |
| sort.c | 4 | 144 | 157 | 105 | 121 | 5 |
| cbelle.c (7943 lines) | 102 | 590 | 3838 | 372 | 4112 | 30 |

cbelle.c (7943 lines) into a program: the time, the size of the cbelle it makes, and the size of the compiler with what it needs to make a program (gcc: cc1, collect2, as, ld; clang: its libraries of LLVM, ld):

| compiler | time | the program | the compiler |
|---|---:|---:|---:|
| cbelle | 102 ms | 161 KB | 161 KB |
| gcc -O0 | 590 ms | 176 KB | 34.0 MB |
| gcc -O2 | 3838 ms | 213 KB | 34.0 MB |
| clang -O0 | 372 ms | 176 KB | 189.5 MB |
| clang -O2 | 4112 ms | 296 KB | 189.5 MB |
| tcc | 30 ms | 177 KB | 282 KB |
