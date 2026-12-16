struct n;
int get(struct n *p) {
    return p->x;
}
struct n {
    int x;
};
int main() {
    return 0;
}
// expect: (3): struct n has no fields here yet (declared ahead: a pointer to it until its fields come)
