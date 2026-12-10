struct a {
    int x;
};
struct b {
    int x;
};
int main() {
    struct a p;
    struct b q;
    p = q;
    return 0;
}
// expect: (10): p: struct a wanted, struct b given
