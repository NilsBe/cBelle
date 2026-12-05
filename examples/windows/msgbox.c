// A message box of Windows: MessageBoxA from user32.dll (#pragma import names the DLL; the functions below it come
// from there, called as stdcall). The answer, OK or Cancel, goes to the console. For every Windows target: x86, x64,
// ARM32 and ARM64 (--target windows-x64 ...). It waits for a click, so the check only translates it.
#include "console.c"

#pragma import user32.dll
int MessageBoxA(unsigned window, const char *text, const char *caption, unsigned type);

enum { MB_OKCANCEL = 1, MB_ICONINFORMATION = 64, IDOK = 1 };

int main() {
    int answer = MessageBoxA(0, "Hello from cBelle!\n\nThis program has no C library: it calls Windows directly.",
                             "cBelle", (unsigned)(MB_OKCANCEL | MB_ICONINFORMATION));
    if (answer == IDOK)
        println("You clicked OK.");
    else
        println("You clicked Cancel.");
    return 0;
}
