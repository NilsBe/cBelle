// The heap of a program on macOS (lib\macos\malloc.c): two blocks of 512 MB, the first and the last byte of each one
// written and read again. On Apple Silicon that is the segment __HEAP up to 1.25 GB above the start of the program
// (the heap begins at 256 MB): it shows that the window of 32-bit offsets is free that far (the shared cache of macOS
// lies about 2 GB above the start). check_macos.sh runs it on a Mac, for macos-x64 and macos-arm64.
// output: heap: 1 GB ok
#include "console.c"
#include "malloc.c"

int main() {
    int n = 512 << 20;
    char *a = malloc((unsigned)n);
    char *b = malloc((unsigned)n);
    if (a == 0 || b == 0) {
        println("heap: no room for 1 GB");
        return 1;
    }
    a[0] = 1;
    a[n - 1] = 2;
    b[0] = 3;
    b[n - 1] = 4;
    if (a[0] == 1 && a[n - 1] == 2 && b[0] == 3 && b[n - 1] == 4) {
        println("heap: 1 GB ok");
        return 0;
    }
    println("heap: wrong bytes");
    return 1;
}
