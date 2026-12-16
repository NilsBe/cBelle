typedef int jmp_buf[8]; int setjmp(jmp_buf env); void longjmp(jmp_buf env, int value);
jmp_buf env;
int main() {
    int r = 1 + setjmp(env);
    return r;
}
// expect: (4): setjmp stands alone, as a value of a variable or as a condition (if (setjmp(env) == 0), switch (setjmp(env)), r = setjmp(env);): longjmp comes back to it without what waits around it
