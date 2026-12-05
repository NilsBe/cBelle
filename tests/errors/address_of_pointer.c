struct p {
    int x;
    struct p *next;
};
struct p g;
int main() {
    int v = &g.next;
    return v;
}
// expect: (7): &: not for struct p * (there is no pointer to a pointer)
