struct p {
    int x;
    struct p *next;
};
struct p g;
int main() {
    int v = g;
    return v;
}
// expect: (7): a struct gives a value by a field (g.field) or by & (&g)
