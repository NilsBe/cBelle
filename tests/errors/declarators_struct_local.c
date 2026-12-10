struct node {
    int value;
};
int main() {
    struct node *p = 0, n = p;
    return 0;
}
// expect: (5): n: struct node wanted, struct node * given
