// K&R 6.9: bit-fields, flags with is_keyword, is_extern and is_static, and the same with masks
#include <stdio.h>

#define KEYWORD 01
#define EXTERNAL 02
#define STATIC 04

struct {
    unsigned int is_keyword : 1;
    unsigned int is_extern : 1;
    unsigned int is_static : 1;
    unsigned int level : 4;
} flags;

struct rgb {
    unsigned int red : 5;
    unsigned int green : 6;
    unsigned int blue : 5;
};

int main() {
    int mflags = 0;
    struct rgb c;

    mflags |= EXTERNAL | STATIC;
    printf("%d\n", mflags);
    mflags &= ~(EXTERNAL | STATIC);
    printf("%d\n", mflags);
    if ((mflags & (EXTERNAL | STATIC)) == 0)
        printf("neither external nor static\n");

    flags.is_extern = flags.is_static = 1;
    printf("%d %d %d\n", flags.is_keyword, flags.is_extern, flags.is_static);
    flags.is_extern = flags.is_static = 0;
    if (flags.is_extern == 0 && flags.is_static == 0)
        printf("cleared\n");
    flags.is_keyword = mflags + 3;
    printf("%d\n", flags.is_keyword);
    flags.level = 9;
    flags.level += 10;
    printf("level %d\n", flags.level);
    flags.level++;
    printf("level %d\n", flags.level);

    c.red = 31;
    c.green = 40;
    c.blue = mflags + 33;
    printf("%d %d %d\n", c.red, c.green, c.blue);
    c.green = c.green * 2;
    printf("%d %d\n", c.green, c.red + c.blue);
    return 0;
}
