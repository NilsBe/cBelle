// cBelle: a DLL (#pragma dll) with exported functions (#pragma export, int __stdcall): int, unsigned, char *, a struct
// pointer, values, a global with a value, strings as values of pointers of the top level (DllMain puts them in), a
// function of its own that the exports call. check.cmd translates it into dll_test.dll and calls it from dll_use.c
// (and from a Delphi 7 program in Asmonite's tests); the output is dll_use.out.
#pragma dll

struct point {
    int x, y;
};

int calls = 0;
int start = 100;
char *greeting = "hello from the DLL";
char *days[3] = {"mon", "tue", "wed"};
char text[32];

// a function of its own: not exported, the exports call it
int counted(int v) {
    calls++;
    return v;
}

#pragma export
int __stdcall add(int a, int b) {
    return counted(a + b);
}

#pragma export
unsigned __stdcall halve(unsigned u) {
    return counted(1) * (u / 2);
}

#pragma export
char *__stdcall hello() {
    return greeting;
}

#pragma export
char *__stdcall day(int i) {
    if (i < 0 || i > 2) return "none";
    return days[i];
}

// a struct of the caller, by its address
#pragma export
int __stdcall length2(struct point *p) {
    return p->x * p->x + p->y * p->y;
}

// writes into the buffer of the caller, gives its length
#pragma export
int __stdcall upper(char *s, char *out) {
    int n = 0;
    while (s[n] != 0) {
        char c = s[n];
        if (c >= 'a' && c <= 'z') c = c - 32;
        out[n] = c;
        n++;
    }
    out[n] = 0;
    return n;
}

#pragma export
int __stdcall next_number() {
    start++;
    return start;
}

#pragma export
int __stdcall call_count() {
    return calls;
}
