// cBelle: fields of 1 and 2 bytes in a struct, laid out as C does it (plan_sprache.md B3b), on every target, with the
// console functions all have. Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the same lines
// (fields_test.out).
#include "console.c"

void show(char *tag, int a, int b) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    println("");
}

// a at 0, b at 2, c at 4: 8 bytes
struct mixed {
    char a;
    short b;
    int c;
};

// only chars: 3 bytes, an array of them 3 bytes each
struct rgb {
    unsigned char r, g, b;
};

// 2 + 2 + 1 (+ 1): 6 bytes
struct pair {
    unsigned short port;
    short delta;
    char flag;
};

// as the systems have it: sockaddr_in, 16 bytes
struct addr {
    short family;
    unsigned short port;
    unsigned host;
    char zero[8];
};

// char name[5], then an int on 8
struct named {
    char tag;
    char name[5];
    int value;
    short last[3];
};

struct mixed g;
struct rgb pixels[4];
struct pair pairs[3];

int offset(char *field, char *start) {
    return field - start;
}

int sum_rgb(struct rgb *p, int n) {
    int s = 0;
    for (int i = 0; i < n; i++)
        s += p[i].r + p[i].g * 2 + p[i].b * 3;
    return s;
}

int main() {
    show("sizes", (int)sizeof(struct mixed), (int)sizeof(struct rgb));
    show("sizes2", (int)sizeof(struct pair), (int)sizeof(struct addr));
    show("sizes3", (int)sizeof(struct named), (int)sizeof(pixels));
    show("sizes4", (int)sizeof(pairs), (int)sizeof(g.b));
    show("offsets", offset((char *)&g.b, (char *)&g), offset((char *)&g.c, (char *)&g));
    g.a = 300;
    g.b = 40000;
    g.c = -1;
    show("cut", g.a, g.b);
    show("int", g.c, g.a + g.b);
    struct mixed *m = &g;
    m->a++;
    m->b -= 7;
    show("arrow", m->a, m->b);
    for (int i = 0; i < 4; i++) {
        pixels[i].r = i * 10;
        pixels[i].g = 255 - i;
        pixels[i].b = i * 100;
    }
    show("pixels", sum_rgb(pixels, 4), pixels[3].b);
    struct rgb *p = pixels + 2;
    show("pixel 2", p->r + p->g, (int)(p - pixels));
    char *raw = (char *)pixels;
    show("bytes", raw[3], raw[5]);
    pairs[1].port = 65535;
    pairs[1].delta = -2;
    pairs[1].flag = 'x';
    pairs[2].port = pairs[1].port + 2;
    show("pairs", pairs[1].port, pairs[1].delta);
    show("pairs2", pairs[1].flag, pairs[2].port);
    unsigned short *pp = &pairs[1].port;
    *pp = 8080;
    show("pointer", pairs[1].port, (int)(&pairs[1].flag - (char *)pairs));
    struct addr a;
    a.family = 2;
    a.port = 0x5000;
    a.host = 0x0100007F;
    a.zero[0] = 0;
    a.zero[7] = 9;
    show("addr", a.family + a.port, a.zero[7]);
    show("addr bytes", ((char *)&a)[2] + ((char *)&a)[3] * 256, ((char *)&a)[4]);
    struct named n;
    n.tag = 'T';
    n.name[0] = 'a';
    n.name[4] = 'e';
    n.value = 1234567;
    n.last[0] = -1;
    n.last[2] = 7;
    show("named", n.tag + n.name[0] + n.name[4], n.value);
    show("named2", n.last[0] + n.last[2], offset((char *)&n.value, (char *)&n));
    show("named3", offset((char *)n.last, (char *)&n), offset(n.name, (char *)&n));
    struct rgb local[2];
    local[1].g = 77;
    local[0].b = 5;
    show("local", local[1].g + local[0].b, (int)sizeof(local));
    return 0;
}
