#pragma dll
#pragma export
int __stdcall f() {
    return 1;
}
#pragma export
int __stdcall g() {
    return f();
}
// expect: (8): f is exported (__stdcall): other programs call it; the DLL calls a function of its own without __stdcall (one that both call)
