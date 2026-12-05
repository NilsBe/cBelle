int main() {
    return sizeof 5;
}
// expect: (2): sizeof takes a type or a variable: sizeof(int), sizeof x, sizeof p[0], sizeof *p, sizeof p->field
