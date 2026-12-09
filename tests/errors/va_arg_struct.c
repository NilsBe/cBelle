#include <stdarg.h>
struct p {
    int x;
};
int f(int n, ...) {
    va_list ap;
    va_start(ap, n);
    return va_arg(ap, struct p);
}
int main() {
    return f(1, 2);
}
// expect: (8): a struct is used through a pointer here: struct name *p (a struct stands at the top level)
