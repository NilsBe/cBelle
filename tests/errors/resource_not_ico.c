// a C file is not an icon file
#pragma resource icon "resource_not_ico.c"
int main() {
    return 0;
}
// expect: (2): #pragma resource icon: not an icon file (.ico)
