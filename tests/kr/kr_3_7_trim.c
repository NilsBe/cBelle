// K&R 3.7: trim trailing blanks with break, skip negative values with continue
#include <stdio.h>
#include <string.h>

int trim(char s[]) {
    int n;
    for (n = strlen(s) - 1; n >= 0; n--)
        if (s[n] != ' ' && s[n] != '\t' && s[n] != '\n')
            break;
    s[n + 1] = '\0';
    return n;
}

int main() {
    char a[] = "some text   \t \n";
    char b[] = "   ";
    char c[] = "no blanks";
    int v[] = { 4, -2, 9, -8, 0, -1, 15 };
    int i, sum = 0;
    printf("%d [%s]\n", trim(a), a);
    printf("%d [%s]\n", trim(b), b);
    printf("%d [%s]\n", trim(c), c);
    for (i = 0; i < 7; i++) {
        if (v[i] < 0)
            continue;
        sum += v[i];
    }
    printf("sum of non-negative values %d\n", sum);
    return 0;
}
