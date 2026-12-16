#pragma target wasm32-wasi
typedef int jmp_buf[8]; int setjmp(jmp_buf env); void longjmp(jmp_buf env, int value);
jmp_buf env;
int main() {
    if (setjmp(env) == 0) longjmp(env, 1);
    return 0;
}
// expect: (5): setjmp: not on wasm32-wasi (WebAssembly lets no program back into the frame of a call)
