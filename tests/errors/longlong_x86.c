// long long only on the targets with 64-bit registers
long long x;
int main() {
    return 0;
}
// expect: (2): long long is only on windows-x64, windows-arm64, linux-x64, linux-arm64 and macos-x64
