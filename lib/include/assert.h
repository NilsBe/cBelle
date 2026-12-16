// <assert.h> of cBelle: assert(e) does nothing when e is not 0; when it is 0 it writes "file:line: function: Assertion
// `e' failed." to stderr, as glibc, and ends the program with exit code 134 (as abort under a shell of Linux). With
// NDEBUG defined above the #include, assert(e) is left out, e is not evaluated. A header of cBelle is read once.
#include <stdio.h>

#ifdef NDEBUG
#define assert(e) ((void)0)
#else
// (an int, 0 when e holds: cBelle takes no void on one side of ?:)
#define assert(e) ((e) ? 0 : as_failed(#e, __FILE__, __LINE__, __func__))

int as_failed(const char *as_text, const char *as_file, int as_line, const char *as_func) {
    fprintf(stderr, "%s:%d: %s: Assertion `%s' failed.\n", as_file, as_line, as_func, as_text);
    exit(134);
    return 0;
}
#endif
