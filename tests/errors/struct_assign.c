struct p {
    int x;
    struct p *next;
};
struct p a[3];
int main() {
    a[1] = 0;
    return 0;
}
// expect: (7): a struct expected: a variable, a[i], *p, p->s or f()
