// cBelle: functions of other DLLs (#pragma import), cdecl and ... (printf). Windows only: check.cmd compares the
// output with imports.out.
#pragma import msvcrt.dll cdecl
int printf(const char *format, ...);
int sprintf(char *buffer, const char *format, ...);
int strlen(const char *s);
int fflush(char *stream);

#pragma import user32.dll
char *CharUpperA(char *text);

#pragma import kernel32.dll
unsigned GetTickCount();

char buffer[64];

// a function of the program between the imports: its prototype stands under a #pragma import, its body is its own
int twice(int a);

int twice(int a) {
    return a + a;
}

int main() {
    printf("%d + %d = %d\n", 2, 3, 2 + 3);
    printf("%s, %x, %c, %u\n", "text", 255, 'A', 0xFFFFFFFF);
    printf("no arguments behind the format\n");
    sprintf(buffer, "%05d|%s", 42, "ab");
    printf("%s (%d)\n", buffer, strlen(buffer));
    printf("%s\n", CharUpperA(buffer));
    unsigned t = GetTickCount();
    printf("tick %d, twice %d\n", t != 0, twice(21));
    printf("squares:");
    for (int i = 0; i < 4; i++) printf(" %d", i * i);
    printf("\n");
    fflush((char *)0);
    return strlen("four");
}
