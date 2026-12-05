#pragma import msvcrt.dll cdecl
int printf(char *format, ...);
int main() {
    printf(5);
    return 0;
}
// expect: (4): argument 1 of printf: char * wanted, a number given (a pointer takes 0 or a cast: (char *)n)
