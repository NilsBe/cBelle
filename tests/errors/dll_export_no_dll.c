#pragma export
int __stdcall f() {
    return 1;
}
int main() {
    return 0;
}
// expect: (2): f: #pragma export is for a DLL (#pragma dll above, or --dll)
