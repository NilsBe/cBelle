struct node {
    int value;
};
int main() {
    struct node *p = 0, n = p;
    return 0;
}
// expect: (5): n: an array or struct gets its values one by one (there is no = { ... } yet)
