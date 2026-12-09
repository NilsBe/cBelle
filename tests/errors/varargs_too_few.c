int f(int a, int b, ...) {
    return a + b;
}
int main() {
    return f(1);
}
// expect: (5): f takes at least 2 argument(s)
