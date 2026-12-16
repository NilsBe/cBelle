#pragma target linux-arm
// float: not yet on ARM32, the literal already in the lexer
int x = 1.5;
int main() {
    return 0;
}
// expect: (3): float and double are on x86, x64, ARM64 and WebAssembly (not yet on ARM32 and the boards)
