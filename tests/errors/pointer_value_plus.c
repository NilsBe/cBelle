int a = 1;
int *p = &a + 1;
int main() {
    return 0;
}
// expect: (2): p: a pointer of the top level takes &g of a global or the name of an array (alone)
