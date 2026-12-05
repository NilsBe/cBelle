struct p {
    int x;
    struct p *next;
};
int main() {
    struct p *q = 0;
    q = 1 + q;
    return 0;
}
// expect: (7): +: the pointer first: p + n (struct p *)
