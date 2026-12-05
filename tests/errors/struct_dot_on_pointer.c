struct p {
    int x;
    struct p *next;
};
int main() {
    struct p *q = 0;
    return q.x;
}
// expect: (7): a pointer to a struct takes ->: p->field
