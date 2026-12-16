// <signal.h> of cBelle: signal and raise of the C library of the system (msvcrt.dll, libc, libSystem); a handler
// of the program runs when raise sends the signal, SIG_IGN ignores it. Reference: gcc on Linux (signal_test.out).
// Exit code 42.
#include <stdio.h>
#include <signal.h>
int got = 0;
void on_signal(int s) { got = got * 100 + s; }
int main() {
    void (*old)(int) = signal(SIGINT, on_signal);
    printf("old %d\n", old == SIG_DFL);
    raise(SIGINT);
    signal(SIGTERM, on_signal);
    raise(SIGTERM);
    printf("got %d\n", got);
    printf("ign %d\n", signal(SIGINT, SIG_IGN) != SIG_ERR);
    raise(SIGINT);
    printf("done\n");
    return 42;
}
