struct s {
    int a, b;
};
int main() {
    return __builtin_offsetof(struct s, c);
}
// expect: (5): c is no field of struct s
