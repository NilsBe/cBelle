// Args: shows the arguments the program gets. That is the text behind its name in the console ("args one two"), or
// on a run (F9) the text of Run > Parameters. args() gives it as one text ("" without one); the program shows it
// whole, then word by word. The same source for every board with the console (the ESP32, the ESP32-S3, the
// ESP32-C3, the ESP32-S31, the Pico and the Pico 2, also with WiFi): it has no line #pragma target, so Asmonite
// translates it for the board of Project > Target (Windows too). Run it (F9).
// expect-output: no arguments: set some in Run > Parameters, or type them behind the name in the console (args one two)
#include "console.c"

int main() {
    char *a = args();
    if (a[0] == 0) {
        println("no arguments: set some in Run > Parameters, or type them behind the name in the console (args one two)");
        return 0;
    }
    print("the arguments: \"");
    print(a);
    println("\"");
    int n = 0;
    int i = 0;
    while (a[i] != 0) {
        while (a[i] == ' ')
            i++;
        if (a[i] == 0)
            break;
        n++;
        print("  word ");
        print_int(n);
        print(": ");
        while (a[i] != 0 && a[i] != ' ') {
            put_char(a[i]);
            i++;
        }
        println("");
    }
    print_int(n);
    if (n == 1)
        println(" word");
    else
        println(" words");
    return 0;
}
