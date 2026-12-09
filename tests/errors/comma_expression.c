int main() {
    int a = 1;
    a = 2, int b = 3;
    return a;
}
// expect: (3): a declaration stands at the start of a statement, not behind a comma
