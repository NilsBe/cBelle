// K&R 2.3: constants, integer forms and suffixes, character constants and escapes, string concatenation, enum
#include <stdio.h>
#include <string.h>

#define VTAB '\013'
#define BELL '\x7'
#define MAXLINE 1000

enum boolean { NO, YES };
enum escapes { BELLC = '\a', BACKSPACE = '\b', TAB = '\t', NEWLINE = '\n', VTABC = '\v', RETURN = '\r' };
enum months { JAN = 1, FEB, MAR, APR, MAY, JUN, JUL, AUG, SEP, OCT, NOV, DEC };

int main() {
    char line[MAXLINE + 1];
    enum months m;
    enum boolean ok = YES;

    printf("%d %d %d %d\n", 31, 037, 0x1f, 0X1F);
    printf("%ld %lu %u %d\n", 123456789L, 4000000000UL, 40000u, 0x7fffffff);
    printf("%g %g %g\n", 123.4, 1e-2, 1.5e3);
    printf("%d %d %d %d\n", '0', 'A', VTAB, BELL);
    printf("%d %d %d %d %d %d\n", BELLC, BACKSPACE, TAB, NEWLINE, VTABC, RETURN);
    printf("%d %d %d %d\n", '\0', '\\', '\'', '\"');
    printf("%d %d\n", '\101', '\x41');
    printf("hello, " "world" "\n");
    printf("strlen %d, sizeof %d\n", (int)strlen("hello, " "world"), (int)sizeof("hello, " "world"));
    printf("'x' is %d, \"x\" has %d bytes\n", 'x', (int)sizeof("x"));
    for (m = JAN; m <= DEC; m++)
        printf("%d%c", m, m == DEC ? '\n' : ' ');
    printf("ok %d, NO %d, line has %d bytes\n", ok, NO, (int)sizeof line);
    line[0] = '\0';
    printf("[%s] %d\n", line, (int)strlen(line));
    return 0;
}
