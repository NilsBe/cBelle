int f(int a) {
    return a;
}
int main() {
    unsigned p = f;
    return 0;
}
// expect: (5): f is a function: f(...) calls it (a value is only a __stdcall function, its address)
