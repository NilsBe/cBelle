struct point {
    int x;
    int y;
};
int main() {
    int a = 1;
    struct point p[1] = {{a, 2}, {3, 4}};
    return 0;
}
// expect: (7): p: more values than elements
