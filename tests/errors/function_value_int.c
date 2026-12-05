int __stdcall f(int a) {
    return a;
}
int main() {
    int p = f;
    return 0;
}
// expect: (5): p: int wanted, unsigned given
