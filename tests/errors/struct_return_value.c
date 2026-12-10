struct p { int x, y; };
struct p f() { return 3; }
int main() { return 0; }
// expect: (2): a struct expected: a variable, a[i], *p, p->s or f()
