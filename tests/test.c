// a test of the language: the same output with gcc and with cbelle
// (C++: by their names of C, as boot.c gives them)
#ifdef __cplusplus
extern "C" {
#endif
unsigned GetStdHandle(int n);
int WriteFile(unsigned h, const char *buf, unsigned n, char *written, unsigned ov);
unsigned GetProcessHeap();
char *HeapAlloc(unsigned heap, unsigned flags, unsigned bytes);
char *HeapReAlloc(unsigned heap, unsigned flags, char *mem, unsigned bytes);
#ifdef __cplusplus
}
#endif
#ifdef __wasm__
// WebAssembly: those five over WASI
#include "wasm_kernel32.c"
#endif

enum { A, B, C = 10, D, E = C * 2 + (1 << 3), F = -5, G = ~0, H = 7 / 2, I2 = -7 / 2, J = -7 % 3, K = (3 < 4) + (3 == 4) };
enum { SIZE = 8 };
char line_text[256];
int line_length = 0;
char word[4];
int counter = 5;
unsigned big = 0xFFFFFFF0;
const char *greeting;
int table[SIZE];
unsigned words[2];
// several declarators behind one type: at the top level, in a struct, as locals and in the init of a for
int many_a, many_b = 2, many_c[3], *many_p;
char many_text[6], *many_t = 0; const char *many_s;
unsigned many_u = 0xFFFFFFFE, many_v;
struct pair {
    int x, y;
    char tag[4]; const char *name;
    unsigned flags, *bits;
};
struct pair pairs[2], one_pair, *pair_p;
// a struct without pointers (gcc on 64 bits has pointers of 8 bytes): its sizeof is the same for gcc and cbelle
struct box {
    int w, h;
    char label[6];
    unsigned flags;
};
struct box boxes[2], one_box, *box_p;
// the switches #define, #ifdef, #ifndef, #else, #endif: only names of the program (gcc and cbelle define different
// ones); a group that is left out may hold anything, also a #include and a #pragma
#define SWITCH_ONE
#ifdef SWITCH_NONE
#define SWITCH_TWO
#include "not_there.c"
#pragma target pico
int switch_value = 1 } { /* #endif */ "#endif" '#';
#ifdef SWITCH_ONE
int switch_value = 2;
#else
int switch_value = 3;
#endif
#else
#ifndef SWITCH_TWO
int switch_value = 40;  // #else
/* a comment over lines in a group that is read:
#endif
*/
#else
int switch_value = 50;
#endif
#endif
#ifndef SWITCH_ONE
int switch_more = 1;
#else // a comment behind it
    #ifdef SWITCH_ONE
int switch_more = 2;
    #endif
#endif
char small[SIZE];
int calls = 0;
// #define with a value: a number, an expression, a character, a string, a name with a value, the same #define twice;
// const and static (left out), U behind a number
#define DEF_NUMBER 25
#define DEF_SUM DEF_NUMBER + 2   /* without brackets, as in C: DEF_SUM * 2 is 25 + 4 */
#define DEF_CHAR 'x'
#define DEF_TEXT "def" // a comment behind it
#define DEF_MORE DEF_TEXT "ine"
#define DEF_NUMBER 25
#ifdef DEF_NUMBER
int def_seen = 1;
#else
int def_seen = 0;
#endif
static const int def_global = DEF_NUMBER;
static unsigned def_u = 0xCCu;

static int def_twice(const int x) {
    return x * 2;
}
// typedef: a word of a type, a pointer, several behind one type, unsigned char, a struct with a name and one without,
// a pointer to a struct, the name of another typedef (no sizeof of a pointer: gcc has 8 bytes on 64 bits)
typedef unsigned DWORD, *LPDWORD;
typedef unsigned char BYTE;
typedef char *LPSTR;
typedef struct tpoint {
    int x, y;
} POINT;
typedef struct {
    int w;
    unsigned flags;
    char tag[4];
} TBOX;
typedef POINT *PPOINT;
typedef DWORD WORD32;
POINT tpoints[2];
TBOX tbox;
DWORD twords[2];

static DWORD tsum(DWORD a, LPDWORD p) {
    return a + *p;
}

void flush_line() {
    WriteFile(GetStdHandle(-11), line_text, (unsigned)line_length, word, 0);
    line_length = 0;
}
void ch(int c) {
    if (line_length == 256) flush_line();
    line_text[line_length] = c;
    line_length++;
}
void str(const char *s) {
    for (int i = 0; s[i] != 0; i++) ch(s[i]);
}
void unum(unsigned v) {
    if (v >= 10) unum(v / 10);
    ch('0' + (int)(v % 10));
}
void num(int v) {
    if (v < 0) {
        ch('-');
        unum((unsigned)(-v));
    } else unum((unsigned)v);
}
void show(const char *name, int v) {
    str(name);
    str(" = ");
    num(v);
    ch('\n');
}
void showu(const char *name, unsigned v) {
    str(name);
    str(" = ");
    unum(v);
    ch('\n');
}
int fib(int n) {
    if (n < 2) return n;
    return fib(n - 1) + fib(n - 2);
}
int called(int v) {
    calls++;
    return v;
}
int sum(int *p, int n) {
    int r = 0;
    for (int i = 0; i < n; i++) r += p[i];
    return r;
}
int length(const char *s) {
    const char *p = s;
    while (p[0] != 0) p++;
    return p - s;
}
int *grown(int *p, int n) {
    if (p == 0) return (int *)HeapAlloc(GetProcessHeap(), 8, (unsigned)(4 * n));
    return (int *)HeapReAlloc(GetProcessHeap(), 8, (char *)p, (unsigned)(4 * n));
}
// / and % by numbers (powers of 2 without a division, others through ecx): a hash of the results
int hash = 0;
void mix(int v) {
    hash = hash * 31 + v;
}
void divide_int(int x) {
    mix(x / 1); mix(x % 1); mix(x / 2); mix(x % 2); mix(x / 8); mix(x % 8); mix(x / 1024); mix(x % 1024);
    mix(x / 3); mix(x % 3); mix(x / 10); mix(x % 10); mix(x / -4); mix(x % -4); mix(x / 1073741824);
}
void divide_unsigned(unsigned x) {
    mix((int)(x / 1)); mix((int)(x % 2)); mix((int)(x / 8)); mix((int)(x % 1024)); mix((int)(x / 3));
    mix((int)(x % 10)); mix((int)(x / 0x80000000)); mix((int)(x % 0x80000000));
}
void nothing() { }
// six locals in one declaration (the frame counts its commas), a call with commas in it
int spread() {
    int a = 1, b = a + 1, c = sum(table, 0), d = called(4), e, *p = table;
    e = a + b + c + d;
    p[0] = e;
    const char *s = "xyz", *t = s + 1;
    unsigned u = 3, *w = words;
    w[1] = u;
    return p[0] * 100 + t[0] - s[0] + (int)w[1];
}
int one() { return 1; }
// switch: cases with chars, falling through, return out of it, default
int kind(int c) {
    switch (c) {
    case 'a':
    case 'e':
        return 1;
    case '0':
        return 2;
    default:
        return 0;
    }
}
// switch in a loop: break leaves the switch, continue goes on with the loop; a constant expression as a case; a
// switch inside a switch with the same values; a switch over unsigned
int switches(int n) {
    int total = 0;
    for (int i = 0; i < n; i++) {
        switch (i) {
        case 0:
            total += 1;
            break;
        case 1 + 1:
            total += 10;
        case A | 4:
            total += 100;
            break;
        case 3:
            continue;
        case 6:
            switch (i - 6) {
            case 0:
                total += 20000;
                break;
            case 6:
                total += 40000;
            }
            break;
        default:
            total += 1000;
        }
        total += 10000;
    }
    unsigned u = 0xFFFFFFFF;
    switch (u) {
    case 0xFFFFFFFF:
        total += 7;
        break;
    case 0:
        total = 0;
    }
    return total;
}

int main() {
    show("A", A); show("B", B); show("C", C); show("D", D); show("E", E); show("F", F); show("G", G);
    show("H", H); show("I2", I2); show("J", J); show("K", K);
    int a = 17;
    int b = -5;
    show("a+b", a + b); show("a-b", a - b); show("a*b", a * b); show("a/b", a / b); show("a%b", a % b);
    show("b/a", b / a); show("b%a", b % a); show("-a", -a); show("~a", ~a); show("!a", !a); show("!0", !0);
    show("a&b", a & b); show("a|b", a | b); show("a^b", a ^ b); show("a<<3", a << 3); show("b>>1", b >> 1);
    show("prec1", 1 + 2 * 3 - 4 / 2); show("prec2", 1 << 2 + 1); show("prec3", 6 & 3 == 3); show("prec4", (6 & 3) == 3);
    show("prec5", 1 | 2 ^ 3 & 4); show("prec6", 10 - 3 - 2); show("prec7", 2 * 3 % 4); show("prec8", 1 < 2 == 1);
    show("prec9", -2 * -3); show("prec10", !1 + 1); show("prec11", ~1 & 7); show("prec12", 8 >> 1 << 2);
    show("a<b", a < b); show("a>b", a > b); show("a<=17", a <= 17); show("a>=18", a >= 18); show("a==17", a == 17);
    show("a!=17", a != 17);
    unsigned u = 0xFFFFFFF0;
    unsigned w = 16;
    showu("u", u); showu("u+w", u + w); showu("u/w", u / w); showu("u%7", u % 7); showu("u>>4", u >> 4);
    showu("u<<4", u << 4); show("u<w", u < w); show("u>w", u > w); show("(int)u<0", (int)u < 0);
    showu("0x80000000>>4", 0x80000000 >> 4); showu("big", big); show("big>16", big > 16);
    showu("u*3", u * 3); showu("-w", -w); showu("~w", ~w); show("(int)u", (int)u); showu("(unsigned)b", (unsigned)b);
    show("u==0xFFFFFFF0", u == 0xFFFFFFF0); show("int max", 2147483647); show("wrap", 2147483647 + a);
    // && and || compute the right side only when it is needed
    show("and", called(0) && called(1)); show("calls", calls);
    show("or", called(1) || called(0)); show("calls", calls);
    show("and3", called(1) && called(2) && called(3)); show("calls", calls);
    show("or3", called(0) || called(0) || called(5)); show("calls", calls);
    show("mix", 0 && 1 || 1); show("mix2", 1 || 0 && 0); show("mix3", (1 || 0) && 0); show("not", !(a > 3 && b < 0));
    // loops
    int total = 0;
    for (int i = 0; i < 10; i++) {
        if (i == 3) continue;
        if (i == 8) break;
        total += i;
    }
    show("for", total);
    total = 0;
    int i = 10;
    while (i > 0) {
        i -= 3;
        if (i == 4) continue;
        total += i;
    }
    show("while", total); show("i", i);
    total = 0;
    for (i = 0; i < 4; i++) for (int j = i; j < 4; j++) total += i * j;
    show("nested", total); show("i", i);
    for (;;) {
        total--;
        if (total < 20) break;
    }
    show("forever", total);
    int k = 0;
    for (; k < 5;) k += 2;
    show("k", k);
    // arrays and pointers
    for (i = 0; i < SIZE; i++) table[i] = i * i;
    table[2] += 100; table[3]++; table[4]--; table[5] <<= 2; table[6] %= 5; table[7] ^= 0xFF;
    for (i = 0; i < SIZE; i++) { num(table[i]); ch(' '); }
    ch('\n');
    show("sum", sum(table, SIZE));
    int *p = table;
    p[1] = -1;
    show("p[1]", table[1]); show("p==table", p == table); show("p!=0", p != 0);
    for (i = 0; i < SIZE - 1; i++) small[i] = 'a' + i;
    small[SIZE - 1] = 0;
    small[0] -= 32; small[1]++; small[2] |= 0x80; small[3] = 300;
    str(small + 4); ch('\n');
    show("small[0]", small[0]); show("small[1]", small[1]); show("small[2]", small[2]); show("small[3]", small[3]);
    show("length", length("hello")); show("empty", length(""));
    greeting = "hi\tthere\\ \"q\" \x41\x7a\0hidden";
    str(greeting); ch('\n');
    show("g[2]", greeting[2]); show("'\\n'", '\n'); show("'\\''", '\''); show("'\\xff'", '\xff'); show("' '", ' ');
    const char *q = greeting + 3;
    q += 2; q--; q = q - 1; q = 1 + q;
    show("q-g", q - greeting); show("q>g", q > greeting); show("q[0]", q[0]);
    // memory that grows
    int *v = 0;
    int n = 0;
    for (i = 0; i < 1000; i++) {
        if ((n & (n - 1)) == 0) v = grown(v, 2 * n + 1);
        v[n] = i * 3;
        n++;
    }
    show("grown", sum(v, n)); show("v[999]", v[999]); show("fresh", v[1000]);
    // a block has its own locals
    {
        int inner = 5;
        total = inner;
    }
    {
        int inner = 7;
        total += inner;
    }
    show("blocks", total);
    if (a > 0) if (b > 0) total = 1; else total = 2;
    show("dangling", total);
    if (a < 0) total = 1; else if (b < 0) total = 3; else total = 4;
    show("chain", total);
    counter += fib(20);
    counter++;
    show("counter", counter);
    nothing();
    one();
    show("big expr", ((a + b) * (a - b) + fib(10)) / (one() + one()) - table[2] % 7 + (small[1] << 2));
    table[0] = 0; table[1] = 7; table[2] = -7; table[3] = 8; table[4] = -9; table[5] = 2147483647;
    table[6] = -2147483647 - 1; table[7] = -1025;
    for (i = 0; i < SIZE; i++) {
        divide_int(table[i]);
        divide_int(table[i] + 1);
    }
    show("divide int", hash);
    hash = 0;
    for (i = 0; i < SIZE; i++) divide_unsigned((unsigned)table[i]);
    show("divide unsigned", hash);
    // *p is p[0]: on both sides of =, with += and (*p)++, in expressions
    int *ip = table;
    *ip = 5;
    *ip += 2;
    (*ip)++;
    *ip <<= 1;
    show("*ip", *ip); show("table[0]", table[0]); show("-*ip", -*ip + *ip * 2); show("!*ip", !*ip);
    char *cp = small;
    *cp = 'x';
    *(cp + 1) = 'y';
    (*cp)--;
    show("*cp", *cp); show("*(cp+1)", *(cp + 1)); show("*abc", *"abc"); show("*(abc+2)", *("abc" + 2));
    unsigned *up = words;
    *up = 0xFFFFFFF0;
    *up += 1;
    showu("*up", *up); show("*up>16", *up > 16); showu("*up>>4", *up >> 4);
    // several declarators
    many_a = 5;
    many_c[2] = many_a + many_b;
    many_p = many_c;
    many_s = "hi";
    many_text[0] = 'q';
    many_v = many_u + 1;
    show("many", many_a + many_b + many_p[2] + many_s[1] + many_text[0] + (many_t == 0));
    showu("many_v", many_v);
    pairs[1].x = 3;
    pairs[1].y = 4;
    pairs[1].tag[2] = 'g';
    pairs[1].name = "pair";
    pairs[1].flags = 0x80000000;
    pairs[1].bits = words;
    one_pair.y = 9;
    pair_p = &pairs[1];
    show("pair", pair_p->x * pair_p->y + pair_p->tag[2] + pair_p->name[1] + one_pair.y);
    showu("pair flags", pair_p->flags | (unsigned)(pair_p->bits == words));
    show("spread", spread());
    int f1 = 0, f2 = 0;
    for (int fi = 0, fj = 10; fi < fj; fi++) {
        f1 += fi;
        f2 += fj;
    }
    show("for two", f1 * 1000 + f2);
    // do ... while: the body at least once, continue goes to the condition, break out of it
    int d = 0, once = 0, dn = 0, ds = 0, db = 0, dl = 0;
    do d++; while (d < 5);
    do {
        once++;
    } while (0);
    show("do", d * 10 + once);
    do {
        dn++;
        if (dn % 2 == 0) continue;
        ds += dn;
    } while (dn < 9);
    show("do continue", dn * 100 + ds);
    do {
        db++;
        if (db == 3) break;
    } while (1);
    const char *dp = "abcd";
    do dl++; while (dp[dl] != 0 && dl < 10);
    show("do break", db * 10 + dl);
    int outer = 0, inner_total = 0;
    do {
        int inner = 0;
        do inner += 2; while (inner < outer);
        inner_total += inner;
        outer++;
    } while (outer <= 3);
    show("do nested", inner_total);
    show("switch", switches(8));
    show("switch kind", kind('e') * 1000 + kind('a') * 100 + kind('0') * 10 + kind('z'));
    // ?: only one side is computed; in a condition, beside a number, nested, with pointers and unsigned
    int q1 = 3, q2 = 0, qn = 0;
    calls = 0;
    int qc = (q1 > 2 ? called(10) : called(20)) + (q2 ? called(1) : called(2)) * 100;
    show("?: one side", qc + calls * 1000);
    if (q1 == 3 ? q2 < 1 : q2 > 1) qn += 1;
    if (q2 ? 0 : q1) qn += 10;
    while ((qn < 100 ? qn : 0) != 0 && qn < 50) qn += 20;
    show("?: condition", qn);
    show("?: number", ((q1 ? 3 : 4) == 3) + ((q2 ? 3 : 4) == 4) * 10 + (q1 < (q2 ? 1 : 5)) * 100 + (q1 ? 7 : 8) * 1000);
    show("?: nested", (q1 > 5 ? 1 : q1 > 2 ? 2 : 3) * 10 + (q2 ? 4 : q1 ? (q1 == 3 ? 5 : 6) : 7));
    const char *qs = q1 ? "yes" : 0, *qt = q2 ? "yes" : 0;
    unsigned qu = q1 ? 0xFFFFFFF0 : words[0];
    show("?: pointer", (qs[1] == 'e') + (qt == 0) * 10 + (qu > 16) * 100 + (q1 ? -1 : 1) * 1000);
    // pointer arithmetic: by elements of int, unsigned and a struct of 24 bytes; p - q counts elements
    for (int ti = 0; ti < SIZE; ti++) table[ti] = ti * ti;
    int *tp = table + 2, *te = &table[SIZE], two = 2;
    tp = tp + two;
    tp -= 1;
    tp++;
    show("p + n", tp[0] * 100 + *(tp - 3) * 10 + *(table + 1) + (int)(te - tp) * 1000);
    int tn = 0;
    for (int *it = table; it < te; it++) tn += *it;
    for (int *it = te - 1; it > table + 1; it -= 2) tn += 1000;
    show("p++ loop", tn);
    unsigned *wp = words;
    wp[0] = 5;
    wp[1] = 6;
    wp++;
    showu("unsigned *", *wp + *(wp - 1) * 10 + (unsigned)(wp - words) * 100);
    struct pair *pp = pairs, *pe = pairs + 2;
    pp->x = 11;
    pp++;
    pp->x = 22;
    struct pair *pq = pp - 1;
    // commas in the init and the step of a for: lists of statements
    int ca, cb, cs = 0;
    for (ca = 0, cb = 10; ca < cb; ca++, cb--) cs += cb - ca;
    show("for comma", cs * 100 + ca * 10 + cb);
    int cn = 0;
    for (int *cw = table, cq = 0; cw < te; cw += 2, cq++, cn += cq) cs += *cw;
    show("for comma pointer", cs * 100 + cn);
    // sizeof of an expression: arrays whole, elements, fields, a struct through a pointer, locals, a constant
    show("sizeof arrays", sizeof line_text + sizeof table * 1000 + sizeof many_text * 100000);
    show("sizeof struct", sizeof boxes + sizeof one_box * 100 + sizeof *box_p * 10000 + sizeof boxes[1].label * 1000000);
    show("sizeof element", sizeof word[0] + sizeof *greeting * 10 + sizeof many_u * 100 + sizeof(table[0]) * 1000
         + sizeof qs[0] * 10000 + sizeof *tp * 100000 + sizeof SIZE * 1000000);
    show("sizeof field", sizeof box_p->label + sizeof box_p->w * 10 + sizeof one_box.flags * 100 + sizeof (many_c) * 1000);
    show("switches", switch_value + switch_more);
    show("struct *", pq->x + pp->x * 100 + (int)(pe - pairs) * 10000 + (pp > pairs) * 100000);
    show("define", DEF_SUM * 2 + def_seen * 1000 + def_twice(DEF_CHAR) * 10000);
    const char *const def_p = DEF_MORE "\n";
    str(def_p);
    showu("0xCCu", 0xCCu + 7u + def_u + 3000000000u);
    const int def_local = 4;
    show("const static", def_global + def_twice(3) + def_local * 100);
    DWORD td = 7u;
    twords[1] = 30u;
    BYTE *tb = (BYTE *)"AB";
    LPSTR ts = (LPSTR)tb;
    showu("typedef", tsum(td, twords + 1) + (DWORD)tb[1] * 100 + (WORD32)sizeof(POINT) * 10000
          + (unsigned)sizeof(TBOX) * 100000);
    PPOINT tq = tpoints + 1;
    tq->x = 4;
    tq->y = 5;
    tbox.w = 9;
    show("typedef struct", tq->x * 10 + tq->y + tbox.w * 100 + (int)sizeof(BYTE) * 1000 + ts[0] * 10000);
    str("done\n");
    flush_line();
    return 42;
}
