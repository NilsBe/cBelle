#pragma dll
#pragma export
int x;
// expect: (2): #pragma export stands above a function of the DLL: int __stdcall add(int a, int b)
