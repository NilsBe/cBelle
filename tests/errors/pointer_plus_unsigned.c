int a[4];
int main() {
    int *p = a;
    unsigned u = 1;
    p = p + u;
    return 0;
}
// expect: (5): +: int * with unsigned
