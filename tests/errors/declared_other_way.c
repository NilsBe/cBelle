int f(int a);
int f(unsigned a) {
    return 1;
}
int main() {
    return 0;
}
// expect: (2): f is declared in another way above
