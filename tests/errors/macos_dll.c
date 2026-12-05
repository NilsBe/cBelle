#pragma target macos-x64
#pragma import kernel32.dll
int GetTickCount();
int main() { return GetTickCount(); }
// expect: (2): a DLL of Windows: on macOS the functions come from the libSystem (or another library: #pragma import /usr/lib/libz.dylib)
