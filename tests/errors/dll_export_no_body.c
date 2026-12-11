#pragma dll
#pragma export
int __stdcall f();
// expect: (3): f: #pragma export stands above a function with a body
