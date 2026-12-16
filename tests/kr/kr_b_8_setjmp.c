// K&R B8/B9/B1.7: non-local jumps with setjmp and longjmp, signals with signal and raise, errno
#include <stdio.h>
#include <setjmp.h>
#include <signal.h>
#include <errno.h>
#include <stdlib.h>
#include <math.h>

static jmp_buf env;
static int depth;
static volatile sig_atomic_t caught = 0;

void dive(int n) {
    depth = n;
    if (n >= 5)
        longjmp(env, n * 10);
    if (n < 100)
        dive(n + 1);
    printf("never printed\n");
}

void handler(int sig) {
    caught++;
    signal(sig, handler);   /* re-install, as old systems reset it */
}

int checked_div(int a, int b, jmp_buf *where) {
    if (b == 0)
        longjmp(*where, 1);
    return a / b;
}

int main() {
    int r;
    jmp_buf local;
    volatile int tries = 0;
    void (*old)(int);

    r = setjmp(env);
    if (r == 0) {
        printf("setjmp first time\n");
        dive(1);
    } else
        printf("back from depth %d with %d\n", depth, r);

    /* longjmp with 0 gives 1 */
    if (setjmp(local) == 0)
        longjmp(local, 0);
    else
        printf("longjmp 0 arrives as nonzero\n");

    r = setjmp(local);
    tries++;
    if (r == 0)
        printf("10/2 = %d\n", checked_div(10, 2, &local));
    if (tries == 1)
        printf("10/0 = %d\n", checked_div(10, 0, &local));
    else
        printf("division by zero caught, tries %d\n", tries);

    /* signals */
    old = signal(SIGINT, handler);
    printf("old handler was SIG_DFL: %d\n", old == SIG_DFL);
    raise(SIGINT);
    raise(SIGINT);
    printf("caught %d\n", caught);
    signal(SIGTERM, SIG_IGN);
    printf("raise ignored: %d\n", raise(SIGTERM));
    printf("SIG_ERR differs: %d\n", SIG_ERR != SIG_DFL && SIG_ERR != SIG_IGN);

    /* errno */
    printf("sqrt(-1) is nan: %d, EDOM and ERANGE differ: %d\n", isnan(sqrt(-1.0)) != 0, EDOM != ERANGE);
    errno = 0;
    strtol("99999999999999999999", NULL, 10);
    printf("strtol overflow ERANGE: %d\n", errno == ERANGE);
    errno = 0;
    r = fopen("kr_b_8_none.txt", "r") == NULL;
    printf("fopen missing: %d, errno set: %d\n", r, errno != 0);
    return 0;
}
