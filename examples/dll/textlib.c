// A DLL written in cBelle (windows-x86; or --target windows-x64, -arm, -arm64): #pragma dll makes the output a DLL
// (textlib.dll), #pragma export above a function puts it into the export table. Exported functions are __stdcall,
// the convention of the Windows API, so every language that can call Windows can call them: usetext.c (cBelle) and
// usetext.dpr (Delphi 7, 32 bits: the DLL for x86) do.
//
//     cbelle examples\dll\textlib.c -I lib            -> textlib.dll
//     cbelle examples\dll\usetext.c -I lib            -> usetext.exe, next to textlib.dll
//     dcc32 usetext.dpr                               -> usetext.exe of Delphi, the same DLL
//
// On x64 and ARM64 the DLL and every pointer passed to it must lie below 2 GB (cBelle's pointers have 32 bits):
// usetext.c for these targets is such a caller; a usual 64-bit program may pass numbers, not buffers of its own.
//
// The DLL has its own globals; a global with a value is there before the first call. Functions without
// #pragma export (here count) stay inside the DLL.
#pragma dll
#include "console.c"

int calls;
char *version_text = "textlib 1.0, written in cBelle";

// not exported: each exported function counts its call here
void count() {
    calls++;
}

#pragma export
char *__stdcall textlib_version() {
    count();
    return version_text;
}

#pragma export
int __stdcall gcd(int a, int b) {
    count();
    if (a < 0)
        a = -a;
    if (b < 0)
        b = -b;
    while (b != 0) {
        int r = a % b;
        a = b;
        b = r;
    }
    return a;
}

#pragma export
int __stdcall is_prime(int n) {
    count();
    if (n < 2)
        return 0;
    for (int d = 2; d * d <= n; d++)
        if (n % d == 0)
            return 0;
    return 1;
}

// the number of words: runs of characters other than space, tab and line ends
#pragma export
int __stdcall word_count(char *s) {
    count();
    int words = 0;
    int inside = 0;
    for (; *s; s++) {
        int space = *s == ' ' || *s == '\t' || *s == '\n' || *s == '\r';
        if (!space && !inside)
            words++;
        inside = !space;
    }
    return words;
}

// s backwards into out (the caller gives room for strlen(s) + 1 characters); the length
#pragma export
int __stdcall reverse(char *s, char *out) {
    count();
    int n = 0;
    while (s[n])
        n++;
    for (int i = 0; i < n; i++)
        out[i] = s[n - 1 - i];
    out[n] = 0;
    return n;
}

// the DLL writes to the console of the program that loaded it
#pragma export
void __stdcall say(char *s) {
    count();
    print("textlib says: ");
    println(s);
}

#pragma export
int __stdcall call_count() {
    return calls;
}
