// K&R 1.1: the first program, printf with escape sequences, one line in several calls
#include <stdio.h>

int main() {
    printf("hello, world\n");
    printf("hello, ");
    printf("world");
    printf("\n");
    printf("tab:\t|backslash: \\|quote: \"|\n");
    printf("bell code %d, backspace code %d\n", '\a', '\b');
    return 0;
}
