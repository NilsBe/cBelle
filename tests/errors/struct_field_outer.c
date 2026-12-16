struct a {
    int x;
    struct b {
        struct a inner;
    } y;
};
int main() {
    return 0;
}
// expect: (4): inner: a struct does not hold itself (a pointer to it: struct node *next)
