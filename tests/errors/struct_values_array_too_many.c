struct point {
    int x;
    int y;
};
struct point a[2] = {{1, 2}, {3, 4}, {5, 6}};
int main() {
    return 0;
}
// expect: (5): a: more values than elements
