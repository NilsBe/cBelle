// K&R 5.10: command-line arguments, echo with argv as an array and as a pointer
#include <stdio.h>

int main(int argc, char *argv[]) {
    int i;
    char **p;

    printf("argc %d\n", argc);
    for (i = 1; i < argc; i++)
        printf("%s%s", argv[i], (i < argc - 1) ? " " : "");
    printf("\n");
    p = argv;
    i = argc;
    while (--i > 0)
        printf((i > 1) ? "%s " : "%s", *++p);
    printf("\n");
    printf("%c\n", (*++argv)[0]);
    printf("%s\n", argv[argc - 1] == NULL ? "null at the end" : "not null");
    return 0;
}
