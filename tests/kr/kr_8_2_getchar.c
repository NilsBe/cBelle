// K&R 8.2: getchar of its own with read: first unbuffered, then with a buffer of its own
#include <stdio.h>
#include <unistd.h>

#undef getchar

#define BUFSIZE 8

/* one character at a time */
int getchar1(void) {
    char c;
    return (read(0, &c, 1) == 1) ? (unsigned char) c : EOF;
}

/* a buffer refilled by read when empty */
int getchar2(void) {
    static char buf[BUFSIZE];
    static char *bufp = buf;
    static int n = 0;

    if (n == 0) {
        n = read(0, buf, sizeof buf);
        bufp = buf;
    }
    return (--n >= 0) ? (unsigned char) *bufp++ : EOF;
}

int main() {
    int c, i, lines = 0, chars = 0;
    char out[2];

    /* the first line with getchar1 */
    printf("first: ");
    fflush(stdout);
    while ((c = getchar1()) != EOF && c != '\n')
    {
        out[0] = c;
        write(1, out, 1);
    }
    write(1, "\n", 1);

    /* the rest with getchar2 */
    while ((c = getchar2()) != EOF) {
        chars++;
        if (c == '\n')
            lines++;
    }
    printf("rest: %d lines, %d characters\n", lines, chars);
    for (i = 0; i < 2; i++)
        printf("after end: %d\n", getchar2() == EOF);
    return 0;
}
