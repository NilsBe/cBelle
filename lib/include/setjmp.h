// <setjmp.h> of cBelle: setjmp and longjmp, whose code cbelle makes itself (on every target but wasm32-wasi).
// setjmp(env) keeps in env where its caller stands and gives 0; longjmp(env, v) goes back there from any depth of
// calls, and setjmp gives v (1 for 0). setjmp stands alone, as the value of a variable or as the condition of an if,
// a while or a switch (also with ! in front or == 0 behind it), as C allows it; the function that called setjmp
// must not have returned before longjmp. A header of cBelle is read once.

typedef int jmp_buf[8];

int setjmp(jmp_buf env);
void longjmp(jmp_buf env, int value);
