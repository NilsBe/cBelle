#pragma target linux-arm
// long long: not yet on ARM32 (on x86, x64, ARM64 and WebAssembly)
long long x;
int main() {
    return 0;
}
// expect: (3): long long is on x86, x64, ARM64 and WebAssembly (not yet on ARM32 and the boards)
