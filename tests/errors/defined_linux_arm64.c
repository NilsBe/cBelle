// the names cbelle defines for linux-arm64
#pragma target linux-arm64
#ifdef __linux__
#ifdef __aarch64__
#ifdef CBELLE_LINUX_ARM64
#ifndef _WIN32
#ifndef __arm__
#ifndef CBELLE_WINDOWS_ARM64
int x = y;
#endif
#endif
#endif
#endif
#endif
#endif
int main() {
    return 0;
}
// expect: (9): y is no constant (a constant stands above its use)
