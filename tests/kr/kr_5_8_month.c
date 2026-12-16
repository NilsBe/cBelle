// K&R 5.8: initialization of pointer arrays, month_name with a static array of strings
#include <stdio.h>

char *month_name(int n) {
    static char *name[] = {
        "Illegal month",
        "January", "February", "March",
        "April", "May", "June",
        "July", "August", "September",
        "October", "November", "December"
    };
    return (n < 1 || n > 12) ? name[0] : name[n];
}

int main() {
    int i;
    char *p;
    for (i = 0; i <= 13; i++)
        printf("%2d %s\n", i, month_name(i));
    p = month_name(9);
    printf("%c%c%c\n", p[0], p[1], *(p + 2));
    printf("%s\n", month_name(-4) + 8);
    return 0;
}
