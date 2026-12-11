#pragma dll
int f() {
    return 1;
}
// expect: (1): a DLL with nothing to call: #pragma export above an int __stdcall function
