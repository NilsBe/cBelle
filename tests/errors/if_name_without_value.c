#define FAST
#if FAST
#endif
int main() {
    return 0;
}
// expect: (2): #if: a name of #define without a value (defined(NAME) asks for it)
