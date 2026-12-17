// The console functions on macOS (--target macos-x64 and macos-arm64): those of Linux, over the libSystem
// (/usr/lib/libSystem.B.dylib), with its numbers where they differ (#ifdef __APPLE__ there). A program takes them with
// #include "console.c" and -I cBelle\lib\macos -I cBelle\lib.
#include "../linux/console_core.c"
