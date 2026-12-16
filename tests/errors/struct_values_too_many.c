struct point {
    int x;
    int y;
};
struct point p = {1, 2, 3};
int main() {
    return 0;
}
// expect: (5): p: more values than fields
