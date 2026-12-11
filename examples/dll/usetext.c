// Calls textlib.dll, the DLL of textlib.c: #pragma import names the DLL, the declarations below it are its
// functions, called as __stdcall. Windows looks for the DLL next to the program. usetext.dpr does the same in
// Delphi 7.
//
//     cbelle examples\dll\textlib.c -I lib
//     cbelle examples\dll\usetext.c -I lib
//     usetext
//
// expect-output: textlib 1.0, written in cBelle
// expect-output: gcd(84, 36) = 12
// expect-output: primes below 30: 2 3 5 7 11 13 17 19 23 29
// expect-output: words: 4
// expect-output: reversed: Ellebc
// expect-output: textlib says: hello from usetext.c
// expect-output: calls: 34
#include "console.c"

#pragma import textlib.dll
char *textlib_version();
int gcd(int a, int b);
int is_prime(int n);
int word_count(char *s);
int reverse(char *s, char *out);
void say(char *s);
int call_count();

char buffer[32];

int main() {
    println(textlib_version());
    print("gcd(84, 36) = ");
    print_int(gcd(84, 36));
    println("");
    print("primes below 30:");
    for (int n = 1; n < 30; n++)
        if (is_prime(n)) {
            print(" ");
            print_int(n);
        }
    println("");
    print("words: ");
    print_int(word_count("  one DLL,  many callers "));
    println("");
    reverse("cbellE", buffer);
    print("reversed: ");
    println(buffer);
    say("hello from usetext.c");
    print("calls: ");
    print_int(call_count());
    println("");
    return 0;
}
