#define TWICE(x) ((x) * 2)
#if TWICE(1) == 2
#endif
int main() {
    return 0;
}
// expect: (2): #if: a macro with parameters is not there in #if
