unsigned a[4];
int b[4];
int main() {
    unsigned *p = a;
    int *q = b;
    int n = p - q;
    return n;
}
// expect: (6): -: unsigned * with int *
