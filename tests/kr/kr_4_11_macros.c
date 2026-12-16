// K&R 4.11.2: macros with arguments: max, square, swap, #undef, # for strings and ## for names
#include <stdio.h>

#define max(A, B) ((A) > (B) ? (A) : (B))
#define square(x) x * x
#define square2(x) ((x) * (x))
#define swap(t, x, y) { t _z; _z = y; y = x; x = _z; }
#define dprint(expr) printf(#expr " = %d\n", expr)
#define paste(front, back) front ## back
#define STR(x) #x
#define XSTR(x) STR(x)
#define LIMIT 64

int getchar_count = 0;
#define getchar() (getchar_count++, 'x')

int main() {
    int a = 3, b = 7, i = 2;
    int name1 = 11, name2 = 22;
    double p = 1.5, q = 2.5;
    printf("max %d %d\n", max(a, b), max(a * 3, b));
    printf("square %d %d\n", square(i + 1), square2(i + 1));
    swap(int, a, b);
    printf("swapped %d %d\n", a, b);
    swap(double, p, q);
    printf("swapped %.1f %.1f\n", p, q);
    dprint(a / b);
    dprint(max(a, b) * 2);
    printf("paste %d %d\n", paste(name, 1), paste(na, me2));
    printf("%s %s\n", STR(LIMIT), XSTR(LIMIT));
    i = getchar();
    i = getchar();
    printf("%c %d\n", i, getchar_count);
#undef getchar
#undef max
    printf("undef done, LIMIT %d\n", LIMIT);
    return 0;
}
