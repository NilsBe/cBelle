struct p { int x, y; };
struct p f(int a, ...) { struct p r; return r; }
int main() { return 0; }
// expect: (2): f: a struct as a parameter or value only of a function of the program (with a body, without ...)
