int a[4];
int main() {
    int *p = a, *q = a;
    p = q - p;
    return 0;
}
// expect: (4): p: int * wanted, int given
