struct s {
    int a, b;
};
int g = (int)&((struct s *)4)->b;
int main() {
    return g;
}
// expect: (4): a constant of & is offsetof only: (size_t)&((struct name *)0)->field
