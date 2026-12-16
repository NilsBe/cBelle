// K&R 6.1: basics of structures, struct point and struct rect, members, nesting and initialization
#include <stdio.h>
#include <math.h>

struct point {
    int x;
    int y;
};

struct rect {
    struct point pt1;
    struct point pt2;
};

struct { int a, b; } anon = { 3, 4 };

int main() {
    struct point pt;
    struct point maxpt = { 320, 200 };
    struct rect screen;
    double dist;

    pt.x = 3;
    pt.y = 4;
    printf("%d,%d\n", pt.x, pt.y);
    dist = sqrt((double)pt.x * pt.x + (double)pt.y * pt.y);
    printf("%.1f\n", dist);
    printf("%d,%d\n", maxpt.x, maxpt.y);
    screen.pt1.x = 0;
    screen.pt1.y = 0;
    screen.pt2 = maxpt;
    printf("(%d,%d) (%d,%d)\n", screen.pt1.x, screen.pt1.y, screen.pt2.x, screen.pt2.y);
    screen.pt2.x++;
    printf("%d %d\n", screen.pt2.x, maxpt.x);
    printf("%d\n", anon.a * anon.b);
    struct rect r2 = { { 1, 2 }, { 5, 6 } };
    printf("%d\n", (r2.pt2.x - r2.pt1.x) * (r2.pt2.y - r2.pt1.y));
    return 0;
}
