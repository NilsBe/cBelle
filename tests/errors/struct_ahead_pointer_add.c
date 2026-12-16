struct n;
struct n *next(struct n *p) {
    return p + 1;
}
int main() {
    return 0;
}
// expect: (3): struct n has no fields here yet (declared ahead: a pointer to it until its fields come)
