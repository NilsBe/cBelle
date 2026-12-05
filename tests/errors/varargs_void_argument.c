#pragma import msvcrt.dll cdecl
int printf(char *format, ...);
void g() {
}
int main() {
    printf("%d", g());
    return 0;
}
// expect: (6): a function without a value as an argument
