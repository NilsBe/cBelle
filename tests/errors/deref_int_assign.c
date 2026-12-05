int main() {
    int x = 1;
    *x = 2;
    return 0;
}
// expect: (3): *: not for int (* takes a pointer)
