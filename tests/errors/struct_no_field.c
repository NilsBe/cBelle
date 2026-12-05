struct p {
    int x;
    struct p *next;
};
int main() {
    struct p *q = 0;
    return q->z;
}
// expect: (7): z is no field of struct p
