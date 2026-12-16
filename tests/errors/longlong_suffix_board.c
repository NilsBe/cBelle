#pragma target esp32
int main() {
    int x = 5LL;
    return x;
}
// expect: (3): LL: long long is on x86, x64, ARM64 and WebAssembly (not yet on ARM32 and the boards)
