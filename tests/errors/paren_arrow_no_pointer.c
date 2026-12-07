int main() {
    int n = 1;
    return (n + 1)->a;
}
// expect: (3): -> stands behind a pointer to a struct: p->field
