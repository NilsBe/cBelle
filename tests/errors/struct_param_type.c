struct p { int x, y; };
struct q { int x, y; };
int f(struct p a) { return a.x; }
int main() { struct q b; return f(b); }
// expect: (4): f: struct p wanted, struct q given
