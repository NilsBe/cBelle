int main() {
    int x = 1;
    return *x;
}
// expect: (3): *: not for int (* takes a pointer)
