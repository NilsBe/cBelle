// K&R 7.1: turn the input into lower case with getchar, tolower and putchar
#include <stdio.h>
#include <ctype.h>

int main() {
    int c;
    while ((c = getchar()) != EOF)
        putchar(tolower(c));
    return 0;
}
