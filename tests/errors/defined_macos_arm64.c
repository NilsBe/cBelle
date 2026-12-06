// the names cbelle defines for macos-arm64
#pragma target macos-arm64
#ifdef __APPLE__
#ifdef __MACH__
#ifdef __aarch64__
#ifdef __arm64__
#ifdef CBELLE_MACOS_ARM64
#ifndef __x86_64__
#ifndef __linux__
#ifndef _WIN32
int x = y;
#endif
#endif
#endif
#endif
#endif
#endif
#endif
#endif
int main() {
    return 0;
}
// expect: (11): y is no constant (a constant stands above its use)
