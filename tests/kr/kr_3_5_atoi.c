// K&R 3.5: atoi with isspace and isdigit and an optional sign, in a for loop
#include <stdio.h>
#include <ctype.h>

int myatoi(char s[]) {
    int i, n, sign;
    for (i = 0; isspace(s[i]); i++)
        ;
    sign = (s[i] == '-') ? -1 : 1;
    if (s[i] == '+' || s[i] == '-')
        i++;
    for (n = 0; isdigit(s[i]); i++)
        n = 10 * n + (s[i] - '0');
    return sign * n;
}

int main() {
    char *tests[] = { "42", "   -17", "\t+256xyz", "  0", "-2147483647", "abc", "  12 34", "" };
    int i;
    for (i = 0; i < sizeof(tests) / sizeof(tests[0]); i++)
        printf("[%s] -> %d\n", tests[i], myatoi(tests[i]));
    return 0;
}
