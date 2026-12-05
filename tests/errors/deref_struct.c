struct node {
    int value;
};
struct node g;
int main() {
    struct node *p = &g;
    return *p;
}
// expect: (7): *: not for struct node * (a struct is no value: p->field)
