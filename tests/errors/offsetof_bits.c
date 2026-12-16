struct s {
    unsigned a : 3;
} g;
int main() {
    return __builtin_offsetof(struct s, a);
}
// expect: (5): offsetof is not for a bit field (as in C: its bits have no place of their own)
