struct p {
    int x;
    struct p *next;
};
struct r {
    int y;
};
int main() {
    struct p *q = 0;
    struct r *s = 0;
    q = s;
    return 0;
}
// expect: (11): q: struct p * wanted, struct r * given
