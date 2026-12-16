struct s {
    unsigned a : 3;
} g;
int main() {
    return sizeof(g.a);
}
// expect: (5): sizeof is not for a bit field (as in C)
