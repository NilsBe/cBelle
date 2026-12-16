// a header with #pragma once for pp_test.c: included twice, read once (a second time the enum would be there twice)
#pragma once
enum { ONCE_VALUE = 7 };
