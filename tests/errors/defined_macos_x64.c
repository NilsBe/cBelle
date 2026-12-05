// the names cbelle defines for macos-x64
#pragma target macos-x64
#ifdef __APPLE__
#ifdef __MACH__
#ifdef __x86_64__
#ifdef CBELLE_MACOS_X64
#ifndef __linux__
#ifndef _WIN32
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
