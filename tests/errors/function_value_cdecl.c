int f(int a) {
    return a;
}
int main() {
    unsigned p = f;
    return 0;
}
// expect: (5): p: unsigned wanted, int (*)(int) given
