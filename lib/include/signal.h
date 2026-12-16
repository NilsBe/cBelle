// <signal.h> of cBelle on the PC (Windows, Linux, macOS): signal and raise of the C library of the system
// (msvcrt.dll on Windows, the libc on Linux, the libSystem on macOS), the numbers of the system (SIGABRT is 22 on
// Windows, 6 elsewhere). The boards and WebAssembly have no signals. A header of cBelle is read once.
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__)

#ifdef __cplusplus
extern "C" {
#endif
#ifdef _WIN32
#pragma import msvcrt.dll cdecl
#endif
typedef void (*__sighandler_t)(int);       // (as glibc names it)
__sighandler_t signal(int sig, __sighandler_t func);
int raise(int sig);
#ifdef _WIN32
#pragma import kernel32.dll
#endif
#ifdef __cplusplus
}
#endif

typedef int sig_atomic_t;

#define SIG_DFL ((void (*)(int))0)
#define SIG_IGN ((void (*)(int))1)
#define SIG_ERR ((void (*)(int))-1)
#define SIGINT 2
#define SIGILL 4
#define SIGFPE 8
#define SIGSEGV 11
#define SIGTERM 15
#ifdef _WIN32
#define SIGABRT 22
#else
#define SIGABRT 6
#endif

#else
#error <signal.h> is on Windows, Linux and macOS (the boards and WebAssembly have no signals)
#endif
