// cBelle: functions that Windows calls (__stdcall; windows-x86 and windows-x64): the name of such a function is its
// address. x86: Windows pushes the arguments from the last to the first and the function takes them off (ret 4 n);
// x64: they come in rcx, rdx, r8, r9, and the function gives rbx back. Windows only: check.cmd compares the output
// with callback.out (x86 and x64). EnumSystemLocalesA calls back in a loop: a wrong ret would move its stack, a lost
// rbx (each_locale calls lstrlenA: x64_call changes rbx) its state; CallWindowProcA passes four arguments.
#pragma import msvcrt.dll cdecl
int printf(char *format, ...);
int fflush(char *stream);

#pragma import user32.dll
int CallWindowProcA(unsigned proc, int hwnd, int message, int wparam, int lparam);

#pragma import kernel32.dll
int EnumSystemLocalesA(unsigned proc, int flags);
int lstrlenA(char *text);

int calls = 0, eight = 0;
char first_name[16];

// the four arguments in their order: 1, 2, 3, 4 gives 1234
int __stdcall digits(int a, int b, int c, int d) {
    calls++;
    return a * 1000 + b * 100 + c * 10 + d;
}

// a locale as text ("00000409"); 1 goes on, 0 stops after five
int __stdcall each_locale(char *name) {
    if (calls == 0) {
        int i = 0;
        while (name[i] != 0 && i < 15) {
            first_name[i] = name[i];
            i++;
        }
    }
    if (lstrlenA(name) == 8) eight++;
    calls++;
    return calls < 5;
}

int main() {
    unsigned proc = digits;
    printf("digits %d\n", CallWindowProcA(proc, 1, 2, 3, 4));
    printf("again %d\n", CallWindowProcA(digits, 9, 8, 7, 6));
    printf("calls %d, the address twice the same %d\n", calls, proc == digits);
    calls = 0;
    int all = 1;
    for (int round = 0; round < 100; round++) {
        calls = 0;
        EnumSystemLocalesA(each_locale, 1);         // LCID_INSTALLED
        if (calls != 5) all = 0;
    }
    int names = first_name[8] == 0 && first_name[7] != 0 && eight == 500;     // each name has 8 digits
    printf("locales: 100 rounds of 5 calls %d, a name of 8 digits %d\n", all, names);
    fflush((char *)0);
    return 42;
}
