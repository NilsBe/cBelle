struct s {
    int a;
};
struct s g[2];
int main() {
    struct s *p = g;
    (p + 1)->a = "x";
    return 0;
}
// expect: (7): (p+1)->a: int wanted, char * given
