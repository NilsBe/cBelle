// The layout of structs with float and double fields where the systems differ: a double lies on a multiple of 8 on
// Windows (also windows-x86), linux-x64, linux-arm64 and macOS, but on a multiple of 4 on linux-x86 (gcc -m32, the
// i386 System V ABI), as cBelle already places a long long there; the struct is rounded up to match. float always
// lies on a multiple of 4. offsetof and sizeof of each, an array of such structs and the values stored through them.
// Two outputs: fp_layout_test.out (gcc on linux-x64 and linux-arm64; windows-x86, -x64 and -arm64 lay the structs out
// the same: checked with clang of llvm-mingw for i686, x86_64 and aarch64) and fp_layout_test.linux-x86.out (gcc -m32).
// Exit code 42.
#include <stdio.h>
#include <stddef.h>

struct cd {
    char c;
    double d;
};

struct di {
    double d;
    int i;
};

struct fdc {
    float f;
    double d;
    char c;
};

struct sdf {
    short s;
    double d;
    float f;
};

struct cf {
    char c;
    float f;
};

struct inner {
    int i;
    struct cd x;
};

struct lld {
    int i;
    long long ll;
    float f;
    double d;
};

union ud {
    char c[5];
    double d;
};

struct cu {
    char c;
    union ud u;
};

int main() {
    printf("cd %d: %d %d\n", (int)sizeof(struct cd), (int)offsetof(struct cd, c), (int)offsetof(struct cd, d));
    printf("di %d: %d %d\n", (int)sizeof(struct di), (int)offsetof(struct di, d), (int)offsetof(struct di, i));
    printf("fdc %d: %d %d %d\n", (int)sizeof(struct fdc), (int)offsetof(struct fdc, f), (int)offsetof(struct fdc, d),
           (int)offsetof(struct fdc, c));
    printf("sdf %d: %d %d %d\n", (int)sizeof(struct sdf), (int)offsetof(struct sdf, s), (int)offsetof(struct sdf, d),
           (int)offsetof(struct sdf, f));
    printf("cf %d: %d %d\n", (int)sizeof(struct cf), (int)offsetof(struct cf, c), (int)offsetof(struct cf, f));
    printf("inner %d: %d %d\n", (int)sizeof(struct inner), (int)offsetof(struct inner, i),
           (int)offsetof(struct inner, x));
    printf("lld %d: %d %d %d %d\n", (int)sizeof(struct lld), (int)offsetof(struct lld, i),
           (int)offsetof(struct lld, ll), (int)offsetof(struct lld, f), (int)offsetof(struct lld, d));
    printf("ud %d, cu %d: %d\n", (int)sizeof(union ud), (int)sizeof(struct cu), (int)offsetof(struct cu, u));
    struct cd arr[3];
    printf("array %d\n", (int)sizeof arr);
    for (int i = 0; i < 3; i++)
    {
        arr[i].c = 'a' + i;
        arr[i].d = i + 0.5;
    }
    double s = 0;
    struct cd *p = arr;
    for (int i = 0; i < 3; i++)
        s = s + p[i].d * p[i].c;
    printf("sum %d %d\n", (int)s, (int)((char *)&arr[2].d - (char *)arr));
    struct inner in;
    in.i = 3;
    in.x.c = 'z';
    in.x.d = 0.25;
    struct inner in2 = in;
    printf("copy %d %c %d\n", in2.i, in2.x.c, (int)(in2.x.d * 100));
    return 42;
}
