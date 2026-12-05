// included by includes.c; it includes thrice.c, which is next to it (not next to includes.c)
int twice(int a) {
    return a + a;
}

#include "thrice.c"
