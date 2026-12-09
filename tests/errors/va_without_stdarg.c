int f(int n, ...) {
    va_list ap;
    return n;
}
int main() {
    return f(1, 2);
}
// expect: (2): va_list is not known
