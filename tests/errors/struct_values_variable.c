struct point {
    int x;
    int y;
};
int n = 3;
struct point p = {n, 2};
int main() {
    return 0;
}
// expect: (6): n is no constant (a constant stands above its use)
