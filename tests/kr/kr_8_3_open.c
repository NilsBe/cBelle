// K&R 8.3: open, creat, close, unlink: copy a file into a temporary one with read and write, read it back, delete it
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdarg.h>
#include <stdlib.h>

#define PERMS 0666   /* RW for owner, group, others */
#define BUFSIZE 32

/* error: print an error message and die (the book's version with a variable argument list) */
void error(char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    fprintf(stderr, "error: ");
    vfprintf(stderr, fmt, args);
    fprintf(stderr, "\n");
    va_end(args);
    printf("failed\n");
    exit(1);
}

/* cp: copy f1 to f2, return the number of bytes */
int cp(char *from, char *to) {
    int f1, f2, n, total = 0;
    char buf[BUFSIZE];

    if ((f1 = open(from, O_RDONLY, 0)) == -1)
        error("cp: can't open %s", from);
    if ((f2 = creat(to, PERMS)) == -1)
        error("cp: can't create %s, mode %03o", to, PERMS);
    while ((n = read(f1, buf, BUFSIZE)) > 0) {
        if (write(f2, buf, n) != n)
            error("cp: write error on file %s", to);
        total += n;
    }
    close(f1);
    close(f2);
    return total;
}

int main() {
    char buf[BUFSIZE + 1];
    int fd, n;

    printf("copied %d bytes\n", cp("kr_8_3_open.txt", "kr_tmp_8_3.txt"));
    if ((fd = open("kr_tmp_8_3.txt", O_RDONLY, 0)) == -1)
        error("can't open the copy");
    while ((n = read(fd, buf, BUFSIZE)) > 0) {
        buf[n] = '\0';
        printf("[%s]", buf);
    }
    printf("\n");
    close(fd);

    /* append with open(O_WRONLY | O_APPEND) */
    fd = open("kr_tmp_8_3.txt", O_WRONLY | O_APPEND, 0);
    write(fd, "appended\n", 9);
    close(fd);
    fd = open("kr_tmp_8_3.txt", O_RDONLY, 0);
    n = 0;
    while (read(fd, buf, 1) == 1)
        n++;
    close(fd);
    printf("now %d bytes\n", n);

    printf("unlink %d\n", unlink("kr_tmp_8_3.txt"));
    printf("open after unlink %d\n", open("kr_tmp_8_3.txt", O_RDONLY, 0));
    printf("open missing %d\n", open("kr_8_3_missing.txt", O_RDONLY, 0));
    return 0;
}
