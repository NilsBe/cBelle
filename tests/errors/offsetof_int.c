int main() {
    return __builtin_offsetof(int, a);
}
// expect: (2): offsetof takes a struct: offsetof(struct name, field)
