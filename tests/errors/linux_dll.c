#pragma target linux-x86
#pragma import kernel32.dll
int GetTickCount();
int main() { return GetTickCount(); }
// expect: (2): a DLL of Windows: on Linux the functions come from libc.so.6 (or another library: #pragma import libm.so.6)
