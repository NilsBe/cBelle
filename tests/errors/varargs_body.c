int __stdcall f(int a, ...) {
    return a;
}
int main() {
    return 0;
}
// expect: (1): f: __stdcall has no ... (Windows passes a fixed number)
