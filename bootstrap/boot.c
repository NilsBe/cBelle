/* The nine functions of kernel32.dll that cbelle.c uses, with the C library: for the first build of cbelle with
   another C compiler (stage A of the bootstrap). Not part of the compiler.

       gcc -funsigned-char -fwrapv -Dmain=cbelle_main -c cbelle.c
       gcc -c boot.c
       gcc -o cbelle_a cbelle.o boot.o

   It is C and C++ alike (g++, clang++: both files with the same compiler); the nine functions keep their names of C
   there, as cbelle.c declares them.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *files[64];
static char command_line[8192];

#ifdef __cplusplus
extern "C" {
#endif

unsigned GetStdHandle(int n) { (void)n; return 1; }

static void put_count(char *p, size_t n) {
    p[0] = (char)n; p[1] = (char)(n >> 8); p[2] = (char)(n >> 16); p[3] = (char)(n >> 24);
}

int WriteFile(unsigned h, char *buf, unsigned n, char *written, unsigned ov) {
    (void)ov;
    size_t w = fwrite(buf, 1, n, h == 1 ? stdout : files[h]);
    put_count(written, w);
    return w == n;
}

int ReadFile(unsigned h, char *buf, unsigned n, char *got, unsigned ov) {
    (void)ov;
    size_t r = fread(buf, 1, n, files[h]);
    put_count(got, r);
    return !ferror(files[h]);
}

unsigned CreateFileA(char *name, unsigned access, unsigned share, unsigned sec, unsigned disp, unsigned flags,
                     unsigned tmpl) {
    (void)share; (void)sec; (void)disp; (void)flags; (void)tmpl;
    FILE *f = fopen(name, (access & 0x80000000u) ? "rb" : "wb");
    if (!f) return 0xFFFFFFFFu;
    for (unsigned h = 2; h < 64; h++) {
        if (!files[h]) { files[h] = f; return h; }
    }
    fclose(f);
    return 0xFFFFFFFFu;
}

int CloseHandle(unsigned h) {
    int ok = fclose(files[h]) == 0;
    files[h] = 0;
    return ok;
}

char *GetCommandLineA(void) { return command_line; }

unsigned GetProcessHeap(void) { return 1; }

/* HEAP_ZERO_MEMORY: new bytes are 0; the size of a block stands in front of it */
char *HeapReAlloc(unsigned heap, unsigned flags, char *mem, unsigned bytes) {
    (void)heap; (void)flags;
    size_t old = mem ? *(size_t *)(mem - 16) : 0;
    char *p = (char *)realloc(mem ? mem - 16 : 0, (size_t)bytes + 16);
    if (!p) return 0;
    *(size_t *)p = bytes;
    if (bytes > old) memset(p + 16 + old, 0, bytes - old);
    return p + 16;
}

char *HeapAlloc(unsigned heap, unsigned flags, unsigned bytes) {
    return HeapReAlloc(heap, flags, 0, bytes);
}

void ExitProcess(unsigned code) {
    fflush(stdout);
    exit((int)code);
}
#ifdef __cplusplus
}
#endif

int cbelle_main(void);

int main(int argc, char **argv) {
    size_t n = 0;
    for (int i = 0; i < argc; i++) {
        if (n + strlen(argv[i]) + 4 > sizeof command_line) { fprintf(stderr, "command line too long\n"); return 2; }
        n += (size_t)sprintf(command_line + n, i ? " \"%s\"" : "\"%s\"", argv[i]);
    }
    int r = cbelle_main();
    fflush(stdout);
    return r;
}
