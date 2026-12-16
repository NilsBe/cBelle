int f(int a) {
    int a = 1;
    return a;
}
int main() { return f(1); }
// expect: (2): a is there already
