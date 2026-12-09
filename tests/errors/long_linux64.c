#pragma target linux-x64
long x;
int main() {
    return 0;
}
// expect: (2): long has 64 bits on Linux and macOS of 64 bits, cbelle has it only where it has 32: write int (32 bits) or long long (64 bits)
