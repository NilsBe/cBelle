#pragma import user32.dll stdcall
int main() {
    return 0;
}
// expect: (1): no preprocessor: of the lines with # only #include "file" and <header>, #define, #if, #elif, #ifdef, #ifndef, #else, #endif and #pragma import, target, at, subsystem, dll, export
