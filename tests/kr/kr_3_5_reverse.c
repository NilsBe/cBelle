// K&R 3.5: reverse a string in place, two indexes moved with the comma operator
#include <stdio.h>
#include <string.h>

void reverse(char s[]) {
    int c, i, j;
    for (i = 0, j = strlen(s) - 1; i < j; i++, j--) {
        c = s[i];
        s[i] = s[j];
        s[j] = c;
    }
}

int main() {
    char line[100];
    int i, c, k;
    while (1) {
        for (i = 0; i < 99 && (c = getchar()) != EOF && c != '\n'; ++i)
            line[i] = c;
        line[i] = '\0';
        if (c == EOF && i == 0)
            break;
        reverse(line);
        printf("%s\n", line);
        if (c == EOF)
            break;
    }
    k = (i = 3, i * 7);
    printf("comma value %d\n", k);
    return 0;
}
