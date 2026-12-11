#pragma dll
#pragma export
int __stdcall f() {
#pragma export
    return 1;
}
// expect: (4): #pragma export stands at the top level, above a function
