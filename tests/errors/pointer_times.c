int a[4];
int main() {
    int *p = a;
    p = p * 2;
    return 0;
}
// expect: (4): *: not for int * (a pointer takes p[i], p + n, p - n)
