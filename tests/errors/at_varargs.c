#pragma target pico
#pragma at 0x100
int f(char *s, ...);
// expect: (3): f: ... not for a function at an address
