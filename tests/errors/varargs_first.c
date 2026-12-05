#pragma import msvcrt.dll cdecl
int f(...);
int main() {
    return 0;
}
// expect: (2): ... comes behind a parameter: int printf(char *format, ...)
