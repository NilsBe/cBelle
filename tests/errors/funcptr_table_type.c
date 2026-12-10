int add(int a, int b) {
    return a + b;
}
int neg(int a) {
    return -a;
}
int (*ops[2])(int, int) = {add, neg};
int main() {
    return ops[0](1, 2);
}
// expect: (7): neg: int (*)(int, int) wanted, int (*)(int) given
