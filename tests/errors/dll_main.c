#pragma dll
#pragma export
int __stdcall f() {
    return 1;
}
int main() {
    return 0;
}
// expect: (6): a DLL has no main: other programs call its functions (#pragma export)
