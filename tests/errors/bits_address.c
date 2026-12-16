struct s {
    unsigned a : 3;
} g;
int main() {
    unsigned *p = &g.a;
    return 0;
}
// expect: (5): & is not for a bit field (as in C: its bits have no address of their own)
