struct a {
    int x;
};
int main() {
    struct a p, q, r;
    p = q = r;
    return 0;
}
// expect: (6): a struct is assigned with = alone, as a statement: a = b;
