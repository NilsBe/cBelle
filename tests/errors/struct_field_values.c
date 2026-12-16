struct point {
    int x;
    int y;
};
struct rect {
    struct point a;
    struct point b;
};
struct rect r = {{1, 2, 3}};
int main() {
    return 0;
}
// expect: (9): r: more values than fields
