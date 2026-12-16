struct node {
    int value;
    struct node *next;
};
struct node first = {1, 4096};
int main() {
    return 0;
}
// expect: (5): first: a pointer of the top level starts with 0, an address cast to its type, a string or a function
