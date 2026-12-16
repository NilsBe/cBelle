// FILE of <stdio.h> (lib/stdio.c over the handles of console.c): fopen in each mode, fputc, fputs, fprintf, fwrite,
// fgetc, ungetc, fgets, fread (small and past its buffer), fseek, ftell, rewind, feof, ferror, remove, rename,
// stdout and stderr. It writes files into the current folder (check.cmd runs it in the temporary one); the output is
// file_test.out, which gcc on Linux gives too (gcc -funsigned-char).
#include <stdio.h>

char big[3000];
char back[3000];

// the bytes of the file name, -1 if it cannot be opened
int size_of(const char *name) {
    FILE *f = fopen(name, "rb");
    if (f == NULL) return -1;
    fseek(f, 0, SEEK_END);
    int n = (int)ftell(f);
    fclose(f);
    return n;
}

// the file name as text, each line with its number
void show(const char *name) {
    char line[80];
    FILE *f = fopen(name, "r");
    int n = 1;
    if (!f) {
        printf("%s: not there\n", name);
        return;
    }
    while (fgets(line, sizeof line, f) != NULL) {
        printf("%s %d: %s", name, n, line);
        n++;
    }
    printf("%s: end %d, error %d\n", name, feof(f), ferror(f));
    fclose(f);
}

int main() {
    FILE *f = fopen("ft_a.txt", "w");
    printf("open w: %d\n", f != NULL);
    fputc('H', f);
    fputs("ello\n", f);
    int n = fprintf(f, "%d + %d = %d, %s, %5x|\n", 2, 3, 2 + 3, "five", 255);
    printf("fprintf: %d\n", n);
    fwrite("abc\ndef\n", 1, 8, f);
    printf("ftell: %d\n", (int)ftell(f));
    printf("fgetc on w: %d", fgetc(f));
    printf(", error %d\n", ferror(f));
    clearerr(f);
    printf("close: %d\n", fclose(f));
    show("ft_a.txt");

    // append, then read and write in place
    f = fopen("ft_a.txt", "a");
    fputs("more\n", f);
    fclose(f);
    printf("size: %d\n", size_of("ft_a.txt"));
    f = fopen("ft_a.txt", "r+");
    int c = fgetc(f);
    printf("first: %c, ftell %d\n", c, (int)ftell(f));
    ungetc('J', f);
    printf("ungetc: ftell %d", (int)ftell(f));
    printf(", then %c", fgetc(f));
    printf("%c\n", fgetc(f));
    fseek(f, 0, SEEK_SET);
    fputc('Y', f);
    fseek(f, -5, SEEK_END);
    fputs("MORE", f);
    fseek(f, 2, SEEK_SET);
    printf("after seek: %c", fgetc(f));
    fseek(f, 1, SEEK_CUR);
    printf(" %c\n", fgetc(f));
    rewind(f);
    printf("rewind: %c\n", fgetc(f));
    fclose(f);
    show("ft_a.txt");

    // a+ writes at the end even after a seek
    f = fopen("ft_a.txt", "a+");
    fseek(f, 0, SEEK_SET);
    printf("a+ reads: %c\n", fgetc(f));
    fputs("end\n", f);
    fclose(f);
    show("ft_a.txt");

    // binary, bigger than the buffer: fwrite and fread back in pieces
    for (int i = 0; i < 3000; i++) big[i] = i * 7 + i / 256;
    f = fopen("ft_b.bin", "wb");
    printf("fwrite: %d\n", (int)fwrite(big, 3, 1000, f));
    fclose(f);
    printf("size: %d\n", size_of("ft_b.bin"));
    f = fopen("ft_b.bin", "rb");
    int got = (int)fread(back, 1, 10, f);
    got = got + (int)fread(back + 10, 1, 2000, f);
    got = got + (int)fread(back + 2010, 100, 10, f);
    printf("fread: %d, ftell %d, end %d\n", got, (int)ftell(f), feof(f));
    got = (int)fread(back + 2000, 1, 100, f);
    printf("fread at end: %d, end %d\n", got, feof(f));
    int same = 1;
    for (int i = 0; i < 3000; i++)
        if (back[i] != big[i]) same = 0;
    printf("same bytes: %d\n", same);
    fseek(f, 2999, SEEK_SET);
    printf("last: %d", fgetc(f));
    printf(", then %d", fgetc(f));
    printf(", end %d\n", feof(f));
    fseek(f, 0, SEEK_SET);
    printf("end after seek: %d\n", feof(f));
    fclose(f);

    // w+ empties, reads what it wrote
    f = fopen("ft_b.bin", "w+");
    printf("size w+: %d\n", size_of("ft_b.bin"));
    fputs("line one\nline two", f);
    rewind(f);
    char line[80];
    while (fgets(line, 6, f)) printf("[%s]", line);
    printf("\n");
    fclose(f);

    // names
    printf("not there: %d\n", fopen("ft_none.txt", "r") == NULL);
    printf("rename: %d\n", rename("ft_b.bin", "ft_c.txt"));
    printf("old one: %d, new one: %d\n", size_of("ft_b.bin"), size_of("ft_c.txt"));
    printf("remove: %d %d\n", remove("ft_a.txt"), remove("ft_c.txt"));
    printf("removed: %d %d\n", size_of("ft_a.txt"), size_of("ft_c.txt"));
    printf("remove again: %d\n", remove("ft_a.txt"));

    // the standard ones
    fprintf(stdout, "to stdout %d\n", 1);
    fputs("fputs to stdout\n", stdout);
    fputc('!', stdout);
    fwrite("\n", 1, 1, stdout);
    fprintf(stderr, "to stderr (not in the output)\n");
    printf("fflush: %d\n", fflush(stdout));
    return 0;
}
