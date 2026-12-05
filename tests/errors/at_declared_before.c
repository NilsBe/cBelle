void f();
#pragma at 0x100
void f();
// expect: (3): f is declared above without #pragma at
