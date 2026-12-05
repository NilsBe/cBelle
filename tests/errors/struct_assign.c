struct p {
    int x;
    struct p *next;
};
struct p a[3];
int main() {
    a[1] = 0;
    return 0;
}
// expect: (7): a struct or an array cannot be assigned: its fields or elements can
