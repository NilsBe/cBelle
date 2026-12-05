#pragma target pico
int main() {
    unsigned long long x = 1;
    return 0;
}
// expect: (3): long long is only on windows-x64, windows-arm64, linux-x64, linux-arm64 and macos-x64
