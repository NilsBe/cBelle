int __stdcall f(int a) {
    return a;
}
int main() {
    int (*p)(int) = f;
    return 0;
}
// expect: (5): p: int (*)(int) wanted, int (__stdcall *)(int) given
