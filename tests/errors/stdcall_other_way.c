int f(int a);
int __stdcall f(int a) {
    return a;
}
int main() {
    return 0;
}
// expect: (1): f is declared in another way above (with and without __stdcall)
