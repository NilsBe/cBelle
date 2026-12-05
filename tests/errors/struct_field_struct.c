struct p {
    int x;
    struct p *next;
};
struct q {
    struct p inner;
};
int main() {
    return 0;
}
// expect: (6): a struct is used through a pointer here: struct name *p (a struct stands at the top level)
