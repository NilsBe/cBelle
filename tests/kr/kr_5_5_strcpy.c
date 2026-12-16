// K&R 5.5: character pointers, versions of strcpy and strcmp with arrays and with pointers
#include <stdio.h>

void strcpy1(char *s, char *t) {
    int i = 0;
    while ((s[i] = t[i]) != '\0')
        i++;
}

void strcpy2(char *s, char *t) {
    while ((*s = *t) != '\0') {
        s++;
        t++;
    }
}

void strcpy3(char *s, char *t) {
    while ((*s++ = *t++))
        ;
}

int strcmp1(char *s, char *t) {
    int i;
    for (i = 0; s[i] == t[i]; i++)
        if (s[i] == '\0')
            return 0;
    return s[i] - t[i];
}

int strcmp2(char *s, char *t) {
    for ( ; *s == *t; s++, t++)
        if (*s == '\0')
            return 0;
    return *s - *t;
}

int main() {
    char amessage[] = "now is the time";
    char *pmessage = "now is the time";
    char buf[40];
    int sign;

    amessage[0] = 'N';
    printf("%s\n%s\n", amessage, pmessage);
    strcpy1(buf, "one");
    printf("%s\n", buf);
    strcpy2(buf, "two two");
    printf("%s\n", buf);
    strcpy3(buf, amessage);
    printf("%s\n", buf);
    sign = strcmp1("abc", "abd");
    printf("%d %d %d\n", sign < 0, strcmp1("abc", "abc"), strcmp1("b", "a") > 0);
    printf("%d %d %d\n", strcmp2("x", "xy") < 0, strcmp2("same", "same"), strcmp2("zz", "za"));
    pmessage = buf + 4;
    printf("%s %c\n", pmessage, *pmessage);
    return 0;
}
