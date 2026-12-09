#include <stdarg.h>
va_list g;
int f(int n, ...) {
    va_start(g, n);
    return n;
}
int main() {
    return f(1, 2);
}
// expect: (4): g is no local va_list
