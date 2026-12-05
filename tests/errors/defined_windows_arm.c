// the names cbelle defines for windows-arm
#pragma target windows-arm
#ifdef _WIN32
#ifdef __arm__
#ifdef CBELLE_WINDOWS_ARM
#ifndef _WIN64
#ifndef __linux__
#ifndef __aarch64__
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
