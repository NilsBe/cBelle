#pragma target pico
int main() {
    unsigned long long x = 1;
    return 0;
}
// expect: (3): long long is on x86, x64, ARM64 and WebAssembly (not yet on ARM32 and the boards)
