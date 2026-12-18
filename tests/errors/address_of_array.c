int main() {
    int a[3];
    int **p = &a;
    return 0;
}
// expect: (3): p: int ** wanted, int (*)[3] given
