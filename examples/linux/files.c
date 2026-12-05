// A program for Linux that uses the libc directly: a function without a body comes from libc.so.6, printf with its
// "..." too, uname fills a buffer with the name of the system. It writes a file and reads it back with file_write
// and file_read of lib/linux/console.c (open, read, write of the libc). For every Linux target: --target linux-x86,
// linux-x64, linux-arm or linux-arm64 (in Asmonite: Project > Target > Linux ..., it runs in WSL).
// expect-output: system: Linux
// expect-output: wrote cbelle_demo.txt (23 bytes)
// expect-output: read back 23 bytes: written by cBelle, 1+1=2
#include "console.c"

int printf(const char *format, ...);
int uname(char *buf);
int unlink(const char *name);

char uts[400];      // struct utsname: the name of the system first, 65 bytes for each of its texts
char buf[64];

int main() {
    uname(uts);
    printf("system: %s\n", uts);
    const char *text = "written by cBelle, 1+1=";
    // (file_write: 0 done, -1 failed, as on the boards)
    if (file_write("cbelle_demo.txt", text, 23) != 0) {
        printf("cannot write cbelle_demo.txt\n");
        exit(1);
    }
    printf("wrote cbelle_demo.txt (23 bytes)\n");
    int m = file_read("cbelle_demo.txt", buf, 0, 63);
    buf[m] = 0;
    printf("read back %d bytes: %s%d\n", m, buf, 1 + 1);
    unlink("cbelle_demo.txt");
    return 0;
}
