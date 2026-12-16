// offsetof of <stddef.h> (__builtin_offsetof) and as C's headers write it ((size_t)&((T *)0)->f) as a constant: in
// the values of a global table (as tcc's flag tables), an enum, the size of an array, a case, and as a value; nested
// fields, an array field with an index, a union, char and short fields; casts in constants; &(p->f) as a macro
// writes it. The output is offsetof_test.out, which gcc gives too (gcc -m32 -funsigned-char).
#include <stdio.h>
#include <stddef.h>

#define OLD_OFFSETOF(type, field) ((size_t) &((type *)0)->field)

struct inner {
    char tag;
    short count;
    int values[3];
};

typedef struct state {
    int warn_unsupported;
    char flag;
    char name[5];
    short level;
    struct inner in;
    struct inner list[2];
    union {
        int i;
        char b[4];
    } u;
    int last;
} STATE;

typedef struct flag_def {
    unsigned short offset;
    unsigned short flags;
    const char *name;
} FLAG_DEF;

static const FLAG_DEF flag_defs[] = {
    { offsetof(STATE, warn_unsupported), 0, "unsupported" },
    { offsetof(STATE, flag), 1, "flag" },
    { offsetof(STATE, level), 0, "level" },
    { OLD_OFFSETOF(STATE, last), 2, "last" },
    { OLD_OFFSETOF(STATE, in.values[2]), 0, "in.values[2]" },
};

enum { AT_IN = offsetof(struct state, in), AT_U = OLD_OFFSETOF(STATE, u) };

char room[offsetof(STATE, name) + 1];
int casts = (unsigned char)300 + (char)65 + (short)-2 + (unsigned short)70000 + (int)(unsigned)7;

// the field of a STATE at the place at, as an int
int read_at(STATE *s, int at) {
    return *(int *)((char *)s + at);
}

int kind(int at) {
    switch (at) {
    case offsetof(STATE, flag):
        return 1;
    case OLD_OFFSETOF(STATE, level):
        return 2;
    }
    return 0;
}

int main() {
    STATE s;
    for (int i = 0; i < (int)(sizeof flag_defs / sizeof flag_defs[0]); i++)
        printf("%s at %d, flags %d\n", flag_defs[i].name, flag_defs[i].offset, flag_defs[i].flags);
    printf("in %d, u %d, room %d\n", AT_IN, AT_U, (int)sizeof room);
    printf("name %d, in.count %d, in.values %d\n", (int)offsetof(STATE, name), (int)offsetof(STATE, in.count),
           (int)offsetof(STATE, in.values));
    printf("list[1] %d, list[1].values[1] %d\n", (int)offsetof(STATE, list[1]),
           (int)offsetof(STATE, list[1].values[1]));
    printf("u.b[3] %d, last %d, size %d\n", (int)offsetof(STATE, u.b[3]), (int)OLD_OFFSETOF(STATE, last),
           (int)sizeof(STATE));
    printf("inner: tag %d, count %d, values %d\n", (int)offsetof(struct inner, tag),
           (int)offsetof(struct inner, count), (int)offsetof(struct inner, values));
    printf("casts %d\n", casts);
    s.warn_unsupported = 11;
    s.last = 42;
    s.in.values[2] = 7;
    printf("read: %d %d %d\n", read_at(&s, flag_defs[0].offset), read_at(&s, flag_defs[3].offset),
           read_at(&s, flag_defs[4].offset));
    STATE *sp = &s;
    int *pl = &(sp->last), *pv = &(sp->in.values[2]);
    printf("&(p->f): %d %d\n", *pl, *pv);
    int at = 1;
    printf("kind: %d %d %d\n", kind(at + 3), kind((int)offsetof(STATE, level)), kind(0));
    return 0;
}
