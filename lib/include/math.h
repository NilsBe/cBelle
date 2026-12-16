// <math.h> of cBelle, on x86, x64, ARM64 and WebAssembly (the targets with float and double). The functions of C89 come
// from the C library of the system: msvcrt.dll on Windows, libm.so.6 on Linux, the libSystem on macOS (their results
// are those of the system, as with a C compiler there); on wasm32-wasi (WASI has no libm) from math_wasm.c of cBelle.
// round, trunc, fmin, fmax and copysign are in cBelle (math.c), the same on every system; hypot is _hypot of
// msvcrt.dll on Windows. isnan, isinf, isfinite and signbit are macros, so is HUGE_VAL, INFINITY, NAN (the quiet NaN
// 0x7FF8... of glibc, from its bits: inf - inf has another sign on x86 than on ARM64) and the constants M_PI ... of
// POSIX. A header of cBelle is read once.
#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)

#ifdef __cplusplus
extern "C" {
#endif
#ifdef _WIN32
#pragma import msvcrt.dll cdecl
#endif
#ifdef __linux__
#pragma import libm.so.6
#endif
double acos(double x);
double asin(double x);
double atan(double x);
double atan2(double y, double x);
double cos(double x);
double sin(double x);
double tan(double x);
double cosh(double x);
double sinh(double x);
double tanh(double x);
double exp(double x);
double frexp(double x, int *e);
double ldexp(double x, int e);
double log(double x);
double log10(double x);
double modf(double x, double *i);
double pow(double x, double y);
double sqrt(double x);
double ceil(double x);
double fabs(double x);
double floor(double x);
double fmod(double x, double y);
#ifdef _WIN32
double _hypot(double x, double y);
#define hypot _hypot
#elif !defined(__wasm__)
double hypot(double x, double y);
#endif
#ifdef _WIN32
#pragma import kernel32.dll
#endif
#ifdef __linux__
#pragma import libc.so.6
#endif
#ifdef __cplusplus
}
#endif

#include "math.c"
#ifdef __wasm__
#include "math_wasm.c"
#endif

#define HUGE_VAL (1e300 * 1e300)
#define INFINITY (1e300 * 1e300)
#define NAN (mt_nan.d)
#define isnan(x) ((x) != (x))
#define isinf(x) ((x) == (x) && (x) - (x) != 0)
#define isfinite(x) ((x) - (x) == 0)
#define signbit(x) mt_signbit(x)

#define M_E 2.7182818284590452354
#define M_LOG2E 1.4426950408889634074
#define M_LOG10E 0.43429448190325182765
#define M_LN2 0.69314718055994530942
#define M_LN10 2.30258509299404568402
#define M_PI 3.14159265358979323846
#define M_PI_2 1.57079632679489661923
#define M_PI_4 0.78539816339744830962
#define M_1_PI 0.31830988618379067154
#define M_2_PI 0.63661977236758134308
#define M_2_SQRTPI 1.12837916709551257390
#define M_SQRT2 1.41421356237309504880
#define M_SQRT1_2 0.70710678118654752440

#else
#error <math.h> is on x86, x64, ARM64 and WebAssembly (float and double are not yet on ARM32 and the boards)
#endif
