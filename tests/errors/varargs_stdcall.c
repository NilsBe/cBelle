#pragma import user32.dll
int wsprintfA(char *b, char *f, ...);
int main() {
    return 0;
}
// expect: (2): wsprintfA: ... only with cdecl (#pragma import <file> cdecl)
