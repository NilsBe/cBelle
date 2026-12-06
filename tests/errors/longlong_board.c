#pragma target pico
int main() {
    unsigned long long x = 1;
    return 0;
}
// expect: (3): long long is only on the targets of 64 bits (windows-x64, windows-arm64, linux-x64, linux-arm64, macos-x64, macos-arm64)
