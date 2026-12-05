int main() {
    int x = 1;
    return sizeof *x;
}
// expect: (3): x: * takes a pointer, not int
