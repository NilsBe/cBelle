struct p {
    int x;
    struct p *next;
};
struct p {
    int y;
};
int main() {
    return 0;
}
// expect: (5): p: the struct is there twice
