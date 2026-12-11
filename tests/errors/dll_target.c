#pragma target linux-x86
#pragma dll
#pragma export
int __stdcall f() {
    return 1;
}
// expect: (2): #pragma dll: a DLL so far only for windows-x86 and windows-x64
