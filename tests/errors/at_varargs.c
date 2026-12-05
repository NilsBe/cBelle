#pragma target pico
#pragma at 0x100
int f(char *s, ...);
// expect: (3): f: ... only for a function of a DLL (cdecl)
