struct node {
    int value;
    struct node next;
};
int main() {
    return 0;
}
// expect: (3): next: a struct does not hold itself (a pointer to it: struct node *next)
