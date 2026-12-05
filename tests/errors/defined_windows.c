// the names cbelle defines for windows-x86 (the default): a compile error in the group they let through
#ifdef _WIN32
#ifdef __i386__
#ifdef CBELLE_WINDOWS_X86
#ifdef __CBELLE__
#ifndef _WIN64
#ifndef __linux__
#ifndef __x86_64__
#ifndef CBELLE_WINDOWS_X64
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
// expect: (10): y is no constant (a constant stands above its use)
