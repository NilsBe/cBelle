// Hello, world on every board: the program writes "Hello, world!" over the serial output of the board (the console of
// Asmonite on it: the tab Serial shows it). The same source for the ESP32, the ESP32-S3, the ESP32-C3, the ESP32-S31,
// the Raspberry Pi Pico and the Pico 2 (also with WiFi), and Windows: it has no line #pragma target, so Asmonite
// translates it for the board of Project > Target (the board in the tab Serial), and include "console.c" takes the
// functions of the console of that board from cBelle\lib. Run it (F9).
// expect-output: Hello, world!
#include "console.c"

int main() {
    println("Hello, world!");
    return 0;
}
