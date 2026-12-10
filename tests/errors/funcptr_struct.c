struct p { int x, y; };
int f(struct p a) { return a.x; }
int main() {
    int (*g)(struct p) = f;
    return 0;
}
// expect: (4): a struct is used through a pointer here: struct name *p (a struct stands at the top level)
