// the names cbelle defines for linux-arm
#pragma target linux-arm
#ifdef __linux__
#ifdef __arm__
#ifdef CBELLE_LINUX_ARM
#ifndef _WIN32
#ifndef __i386__
#ifndef CBELLE_PICO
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
