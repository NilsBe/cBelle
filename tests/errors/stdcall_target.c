#pragma target linux-x64
int __stdcall f(int a) {
    return a;
}
int main() {
    return 0;
}
// expect: (2): __stdcall: only for a program for Windows (a function that Windows calls)
