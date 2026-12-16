// K&R 6.8: unions, a tagged union with u.ival, u.fval, u.sval in a symbol table entry
#include <stdio.h>

#define NSYM 4

enum { INT, FLOAT, STRING };

union u_tag {
    int ival;
    float fval;
    char *sval;
};

struct {
    char *name;
    int flags;
    int utype;
    union {
        int ival;
        float fval;
        char *sval;
    } u;
} symtab[NSYM];

void print(union u_tag *up, int utype) {
    if (utype == INT)
        printf("int %d\n", up->ival);
    else if (utype == FLOAT)
        printf("float %f\n", up->fval);
    else if (utype == STRING)
        printf("string %s\n", up->sval);
    else
        printf("bad type %d in utype\n", utype);
}

int main() {
    union u_tag u;
    int i;

    u.ival = 42;
    print(&u, INT);
    u.fval = 2.5;
    print(&u, FLOAT);
    u.sval = "a string";
    print(&u, STRING);
    print(&u, 7);
    u.fval = 1.0;
    printf("bits of 1.0f: %x\n", u.ival);

    symtab[0].name = "count";
    symtab[0].utype = INT;
    symtab[0].u.ival = 17;
    symtab[1].name = "pi";
    symtab[1].utype = FLOAT;
    symtab[1].u.fval = 3.25;
    symtab[2].name = "greeting";
    symtab[2].utype = STRING;
    symtab[2].u.sval = "hello";
    symtab[3].name = "neg";
    symtab[3].utype = INT;
    symtab[3].u.ival = -8;
    for (i = 0; i < NSYM; i++) {
        printf("%s: ", symtab[i].name);
        if (symtab[i].utype == STRING)
            printf("%c... ", *symtab[i].u.sval);
        print((union u_tag *)&symtab[i].u, symtab[i].utype);
    }
    printf("%d\n", (int)(sizeof(union u_tag) >= sizeof(float)));
    return 0;
}
