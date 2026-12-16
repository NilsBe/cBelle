int twice(int a) {
    return 2 * a;
}
int main() {
    int (*f)(int) = twice;
    void *p = 0;
    return f == p;
}
// expect: (7): ==: int (*)(int) with void *
