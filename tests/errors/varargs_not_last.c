#pragma import msvcrt.dll cdecl
int f(int a, ..., int b);
int main() {
    return 0;
}
// expect: (2): ... is the last parameter
