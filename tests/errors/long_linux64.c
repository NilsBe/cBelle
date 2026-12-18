#pragma target linux-x64
long x;
int main() {
    int *p = &x;
    return 0;
}
// expect: (4): p: int * wanted, long long * given
