int a[4];
int main() {
    int *p = a, *q = a;
    p = p + q;
    return 0;
}
// expect: (4): +: int * with int *
