// the names cbelle defines for linux-x64
#pragma target linux-x64
#ifdef __linux__
#ifdef __x86_64__
#ifdef CBELLE_LINUX_X64
#ifndef _WIN32
#ifndef __i386__
#ifndef _WIN64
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
