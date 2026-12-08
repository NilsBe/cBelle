struct node {
    int value;
};
int main() {
    struct node *p = 0, n = p;
    return 0;
}
// expect: (5): n: a struct gets its values one by one (there is no = { ... } for it yet)
