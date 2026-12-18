// printf, sprintf and snprintf of lib/printf.c: the output is the same as with the printf of gcc (on Linux).
#include "console.c"
#ifdef __CBELLE__
#include "printf.c"
#else
#include <stdio.h>
#endif

// sprintf and snprintf with what they return
void into_memory() {
    char buf[40];
    int n = sprintf(buf, "[%d|%s|%c]", 42, "abc", 'z');
    printf("sprintf: %s (%d)\n", buf, n);
    n = snprintf(buf, 8, "%s-%d", "hello", 12345);
    printf("snprintf 8: %s (%d)\n", buf, n);
    n = snprintf(buf, 1, "%d", 7);
    printf("snprintf 1: [%s] (%d)\n", buf, n);
    buf[0] = 'x';
    n = snprintf(buf, 0, "%d", 123);
    printf("snprintf 0: %c (%d)\n", buf[0], n);
    n = snprintf(buf, sizeof buf, "%5d|%-5d|%05d", 1, 2, 3);
    printf("snprintf: %s (%d)\n", buf, n);
}

int main() {
    int n = printf("plain text\n");
    printf("returned %d\n", n);
    printf("%d %i %d %d\n", 0, 42, -42, 2147483647);
    printf("%d\n", -2147483647 - 1);
    printf("%u %u\n", 0u, 4294967295u);
    printf("%x %X %o\n", 255, 255, 8);
    printf("%#x %#X %#o %#o %#x\n", 255, 255, 8, 0, 0);
    printf("[%5d] [%-5d] [%05d] [%+d] [% d] [%+d]\n", 42, 42, 42, 42, 42, -42);
    printf("[%.3d] [%8.3d] [%-8.3d] [%08.3d] [%.0d] [%5.0d]\n", 7, 7, 7, 7, 0, 0);
    printf("[%+05d] [% 05d] [%-+6d]\n", 9, 9, 9);
    printf("[%*d] [%-*d] [%*d] [%.*d]\n", 6, 1, 6, 2, -6, 3, 4, 5);
    printf("[%s] [%10s] [%-10s] [%.2s] [%8.3s] [%.*s]\n", "text", "text", "text", "text", "text", 1, "text");
    printf("[%c] [%3c] [%-3c]\n", 'a', 'b', 'c');
    printf("100%%\n");
    printf("[%08x] [%#010x] [%-#8x] [%.4x]\n", 0xbeef, 0xbeef, 0xbeef, 0xbe);
    printf("%hhd %hhu %hd %hu\n", 200, 300, 40000, 70000);
    printf("%ld %lu %lx %zd %zu\n", 5L, 6UL, 255UL, 7, 8);
    printf("[%p] [%10p] [%-10p]\n", (char *)0x1234, (char *)0xab, (char *)0xcd);
    char *none = 0;
    printf("[%p]\n", none);
    printf("%s, %s!\n", "Hello", "World");
    into_memory();
    // a text longer than the buffer of the console
    printf("%s%s%s|%d\n", "0123456789012345678901234567890123456789", "0123456789012345678901234567890123456789",
           "0123456789", 99);
    return 0;
}
