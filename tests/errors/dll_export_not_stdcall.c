#pragma dll
#pragma export
int f() {
    return 1;
}
// expect: (3): f: an exported function is __stdcall, as Windows and Delphi call it: int __stdcall name(...)
