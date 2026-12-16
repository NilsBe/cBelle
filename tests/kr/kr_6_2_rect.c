// K&R 6.2: structures and functions, makepoint, addpoint, ptinrect and canonrect with structures as values
#include <stdio.h>

#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))

struct point {
    int x;
    int y;
};

struct rect {
    struct point pt1;
    struct point pt2;
};

struct point makepoint(int x, int y) {
    struct point temp;
    temp.x = x;
    temp.y = y;
    return temp;
}

struct point addpoint(struct point p1, struct point p2) {
    p1.x += p2.x;
    p1.y += p2.y;
    return p1;
}

int ptinrect(struct point p, struct rect r) {
    return p.x >= r.pt1.x && p.x < r.pt2.x && p.y >= r.pt1.y && p.y < r.pt2.y;
}

struct rect canonrect(struct rect r) {
    struct rect temp;
    temp.pt1.x = min(r.pt1.x, r.pt2.x);
    temp.pt1.y = min(r.pt1.y, r.pt2.y);
    temp.pt2.x = max(r.pt1.x, r.pt2.x);
    temp.pt2.y = max(r.pt1.y, r.pt2.y);
    return temp;
}

void shift(struct point *pp, int d) {
    pp->x += d;
    (*pp).y += d;
}

int main() {
    struct rect screen;
    struct point middle, origin, *pp;

    screen.pt1 = makepoint(640, 480);
    screen.pt2 = makepoint(0, 0);
    middle = makepoint((screen.pt1.x + screen.pt2.x) / 2, (screen.pt1.y + screen.pt2.y) / 2);
    printf("middle %d,%d\n", middle.x, middle.y);
    printf("in raw rect: %d\n", ptinrect(middle, screen));
    screen = canonrect(screen);
    printf("canon (%d,%d) (%d,%d)\n", screen.pt1.x, screen.pt1.y, screen.pt2.x, screen.pt2.y);
    printf("in canon rect: %d\n", ptinrect(middle, screen));
    origin = makepoint(1, 2);
    origin = addpoint(origin, makepoint(10, 20));
    printf("sum %d,%d\n", origin.x, origin.y);
    pp = &origin;
    printf("%d,%d\n", (*pp).x, pp->y);
    shift(pp, 5);
    printf("%d,%d\n", origin.x, origin.y);
    printf("%d\n", ptinrect(makepoint(640, 10), screen));
    struct rect r, *rp = &r;
    r = screen;
    printf("%d %d %d %d\n", r.pt1.x, rp->pt1.x, (r.pt1).x, (rp->pt2).y);
    return 0;
}
