#include <stdarg.h>
int f(int a, int b, ...) {
    va_list ap;
    va_start(ap, a);
    return b;
}
int main() {
    return f(1, 2, 3);
}
// expect: (4): a is not the last parameter, the one in front of the ...
