// cBelle: #include next to the file, nested (inc/twice.c includes thrice.c next to itself) and through -I (libpart.c
// is only in inc/lib). check.cmd: cbelle includes.c -I inc\lib, the output 42 15 7.
#pragma import msvcrt.dll cdecl
int printf(const char *format, ...);

#include "inc/twice.c"
#include "libpart.c"

int main() {
    printf("%d %d %d\n", twice(21), thrice(5), lib_value());
    return 0;
}
