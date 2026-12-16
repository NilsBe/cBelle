int setjmp(int env);
int main() {
    return 0;
}
// expect: (1): setjmp is that of <setjmp.h>: int setjmp(jmp_buf env); void longjmp(jmp_buf env, int value);
