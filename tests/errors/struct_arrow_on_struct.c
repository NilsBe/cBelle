struct p {
    int x;
    struct p *next;
};
struct p g;
int main() {
    return g->x;
}
// expect: (7): a struct takes . and a field: g.field, a[i].field
