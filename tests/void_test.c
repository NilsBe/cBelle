// cBelle: void * (plan_sprache.md G1) on every target, with the console functions all have: a void * takes every
// pointer to data and goes to every one without a cast (locals, globals, parameters, the value of a function, fields,
// arrays, void **), compares with them and with 0, and a cast makes it a pointer to read through. A function of its
// own takes void * as memcpy and qsort do. Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the same lines
// (void_test.out).
#include "console.c"

void show(char *tag, int a) {
    print(tag);
    print(" ");
    print_int(a);
    println("");
}

typedef void *HANDLE;

struct box {
    void *data;
    int count;
};

struct point {
    int x, y;
};

void *slots[4];
HANDLE handle;
int numbers[5] = {5, 1, 4, 2, 3};
char text[8] = "cBelle";

void *same(void *p) {
    return p;
}

// n bytes from s to d, through char pointers (as memcpy)
void copy_bytes(void *d, const void *s, int n) {
    char *to = d;
    const char *from = s;
    for (int i = 0; i < n; i++)
        to[i] = from[i];
}

// the sum of n ints at p
int sum(void *p, int n) {
    int *a = p;
    int s = 0;
    for (int i = 0; i < n; i++)
        s += a[i];
    return s;
}

// a comparison as qsort takes it: two void * that point to ints
int compare_ints(const void *a, const void *b) {
    return *(const int *)a - *(const int *)b;
}

// a sort with a comparison of void * (insertion sort over n elements of size bytes, as qsort)
void sort(void *base, int n, int size, int (*cmp)(const void *, const void *)) {
    char *b = base;
    char tmp[16];
    for (int i = 1; i < n; i++) {
        for (int j = i; j > 0 && cmp(b + (j - 1) * size, b + j * size) > 0; j--) {
            copy_bytes(tmp, b + j * size, size);
            copy_bytes(b + j * size, b + (j - 1) * size, size);
            copy_bytes(b + (j - 1) * size, tmp, size);
        }
    }
}

int main() {
    // locals: from int *, char *, struct point * and back, without a cast
    int a[4] = {10, 20, 30, 40};
    void *v = a;
    int *ip = v;
    show("int", ip[2]);
    char *cp = (char *)v;
    v = text;
    cp = v;
    show("char", cp[1]);
    struct point pt;
    pt.x = 7;
    pt.y = 8;
    v = &pt;
    struct point *pp = v;
    show("struct", pp->y);

    // a cast to read through it
    v = a;
    show("cast", *(int *)v);
    show("cast index", ((int *)v)[3]);
    show("cast char", *((char *)v + 4));

    // compared with pointers of other types and with 0
    show("equal", v == ip);
    show("not equal", v != text);
    v = 0;
    show("zero", v == 0);
    show("not", !v);
    v = a;
    show("true", v ? 1 : 0);

    // globals, a typedef, an array of void *, void **
    handle = &numbers[2];
    show("handle", *(int *)handle);
    slots[0] = a;
    slots[1] = text;
    slots[2] = &pt;
    slots[3] = 0;
    show("slot int", ((int *)slots[0])[1]);
    show("slot char", ((char *)slots[1])[0]);
    show("slot struct", ((struct point *)slots[2])->x);
    show("slot zero", slots[3] == 0);
    void **vp = slots;
    show("void **", *(int *)vp[0]);
    vp++;
    show("void ** step", ((char *)*vp)[2]);

    // fields, parameters, the value of a function
    struct box bx;
    bx.data = a;
    bx.count = 4;
    show("field", sum(bx.data, bx.count));
    show("pass", ((int *)same(a))[0]);
    char *back = same(text);
    show("back", back[5]);

    // as memcpy and qsort
    int b[4];
    copy_bytes(b, a, sizeof(a));
    show("copy", b[3]);
    sort(numbers, 5, sizeof(int), compare_ints);
    for (int i = 0; i < 5; i++)
        show("sorted", numbers[i]);

    // sizeof
    show("sizeof", sizeof(void *));
    show("sizeof slots", sizeof(slots));
    return 0;
}
