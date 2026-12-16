// <stddef.h> of cBelle: NULL, size_t (an unsigned, as on the targets of 32 bits), ptrdiff_t (an int) and offsetof (the place of a field
// in bytes, a constant: __builtin_offsetof of cbelle, as gcc and clang have it).
typedef unsigned size_t;
typedef int ptrdiff_t;

#define NULL 0
#define offsetof(type, field) __builtin_offsetof(type, field)
