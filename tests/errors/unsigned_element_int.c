unsigned a[4];
int main() {
    int i = 1;
    a[0] = i;
    return 0;
}
// expect: (4): a[...]: unsigned wanted, int given
