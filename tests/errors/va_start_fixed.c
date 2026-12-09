#include <stdarg.h>
int f(int a) {
    va_list ap;
    va_start(ap, a);
    return a;
}
int main() {
    return f(1);
}
// expect: (4): va_start: va_start only in a function with ...
