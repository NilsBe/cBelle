struct p {
    int x;
    struct p *next;
};
struct q {
    struct p grid[2][3];
};
int main() {
    return 0;
}
// expect: (6): an array of more dimensions is not a field yet: int m[12], m[i * 4 + j]
