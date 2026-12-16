struct s {
    int a, b;
};
int main() {
    return __builtin_offsetof(struct s, b[1]);
}
// expect: (5): offsetof: [ ] behind a field that is no array
