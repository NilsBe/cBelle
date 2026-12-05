struct p {
    int x;
    struct p *next;
};
int main() {
    struct p *q = 0;
    q->x = "text";
    return 0;
}
// expect: (7): q->x: int wanted, char * given
