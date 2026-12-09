#pragma target linux-x64
long long x = 5L;
int main() {
    return 0;
}
// expect: (2): L: long has 64 bits on Linux and macOS of 64 bits, cbelle has it only where it has 32 (LL: long long)
