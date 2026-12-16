#pragma import msvcrt.dll cdecl
int __stdcall f(int a);
int main() {
    return 0;
}
// expect: (2): f: __stdcall, but its DLL is cdecl (#pragma import x.dll cdecl)
