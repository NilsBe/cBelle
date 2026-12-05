int __stdcall f(int a) {
    return a;
}
int main() {
    return f(1);
}
// expect: (5): f is __stdcall: Windows calls it (the program can with CallWindowProcA)
