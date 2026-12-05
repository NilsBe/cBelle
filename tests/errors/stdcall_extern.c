#pragma import user32.dll
int __stdcall f(int a);
int main() {
    return 0;
}
// expect: (2): f: __stdcall is for a function with a body that Windows calls (a function of a DLL is stdcall anyway)
