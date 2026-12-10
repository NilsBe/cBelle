int main() {
    int (*f)(int, ...);
    return 0;
}
// expect: (2): a pointer to a function with ... is not there
