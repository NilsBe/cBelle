// K&R 2.8: increment and decrement, squeeze, strcat with s[i++], squeeze2 and any (exercises 2-4, 2-5)
#include <stdio.h>

void squeeze(char s[], int c) {
    int i, j;
    for (i = j = 0; s[i] != '\0'; i++)
        if (s[i] != c)
            s[j++] = s[i];
    s[j] = '\0';
}

void strcat2(char s[], char t[]) {
    int i, j;
    i = j = 0;
    while (s[i] != '\0')
        i++;
    while ((s[i++] = t[j++]) != '\0')
        ;
}

void squeeze2(char s1[], char s2[]) {
    int i, j, k;
    for (i = j = 0; s1[i] != '\0'; i++) {
        for (k = 0; s2[k] != '\0' && s2[k] != s1[i]; k++)
            ;
        if (s2[k] == '\0')
            s1[j++] = s1[i];
    }
    s1[j] = '\0';
}

int any(char s1[], char s2[]) {
    int i, k;
    for (i = 0; s1[i] != '\0'; i++)
        for (k = 0; s2[k] != '\0'; k++)
            if (s1[i] == s2[k])
                return i;
    return -1;
}

int main() {
    char s[100] = "mississippi river";
    char t[100] = "abc";
    int n, x;

    n = 5;
    x = n++;
    printf("%d %d\n", x, n);
    x = ++n;
    printf("%d %d\n", x, n);
    x = n--;
    printf("%d %d", x, n);
    printf(" %d\n", --n);
    squeeze(s, 's');
    printf("%s\n", s);
    strcat2(t, "def");
    strcat2(t, "");
    printf("%s\n", t);
    squeeze2(s, "aeiou");
    printf("%s\n", s);
    printf("%d %d %d\n", any("hello", "xyzl"), any("hello", "xyz"), any("hello", "oh"));
    return 0;
}
