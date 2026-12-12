#pragma target linux-x86
#pragma dll
#pragma export
int __stdcall f() {
    return 1;
}
// expect: (2): #pragma dll: a DLL only for Windows (windows-x86, -x64, -arm, -arm64)
