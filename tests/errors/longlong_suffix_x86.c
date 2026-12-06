int main() {
    int x = 5LL;
    return x;
}
// expect: (2): LL: long long is only on the targets of 64 bits (windows-x64, windows-arm64, linux-x64, linux-arm64, macos-x64, macos-arm64)
