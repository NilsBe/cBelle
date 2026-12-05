#pragma import msvcrt.dll cdecl
int printf(char *format, ...);
int main() {
    printf();
    return 0;
}
// expect: (4): printf takes at least 1 argument(s)
