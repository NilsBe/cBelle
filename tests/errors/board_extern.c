#pragma target pico
void f();
void main() {
    f();
}
// expect: (2): f has no body: on a board a function of the console has #pragma at
