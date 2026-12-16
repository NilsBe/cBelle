typedef int (__stdcall *proc)(int);
int __stdcall f(int a) {
    return a;
}
int main() {
    proc p = f;
    return p(1);
}
// expect: (7): a pointer to a __stdcall function: Windows calls it (the program can with CallWindowProcA)
