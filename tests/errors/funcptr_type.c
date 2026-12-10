int add(int a, int b) {
    return a + b;
}
int main() {
    int (*f)(int) = add;
    return f(1);
}
// expect: (5): f: int (*)(int) wanted, int (*)(int, int) given
