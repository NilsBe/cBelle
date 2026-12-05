struct node {
    int value;
};
int main() {
    struct node *p = 0, n;
    return 0;
}
// expect: (5): a struct is used through a pointer here: struct name *p (a struct stands at the top level)
