int twice(int a) {
    return 2 * a;
}
int main() {
    int (*f)(int) = twice;
    return f(1, 2);
}
// expect: (6): too many arguments for the pointer to a function
