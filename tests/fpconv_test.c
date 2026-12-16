// The test program of fpconv.c: each line of stdin a floating literal, out "text double_hi_lo float_bits" in hex.
// From the folder cBelle: bin\cbelle.exe tests\fpconv_test.c fpconv_test.exe -I lib; python tests/fpconv_check.py
// compares it on 20000 literals with strtod and strtof of glibc (gcc in WSL).
#define FPCONV_MAIN
#include "fpconv.c"
