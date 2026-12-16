struct p {
    int x;
} a;
int main() {
    struct p {
        int y;
    } b;
    return 0;
}
// expect: (5): p: the struct is there twice
