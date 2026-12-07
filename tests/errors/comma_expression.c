int main() {
    int a = 1, b = 2;
    int c = (a, b);
    return c;
}
// expect: (3): ")" expected
