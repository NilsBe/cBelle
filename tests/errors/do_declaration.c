int main() {
    do int x = 1; while (0);
    return 0;
}
// expect: (2): a declaration stands in a block: do { int x = e; ... } while (...);
