int main() {
    int x = 1;
    int *p = &x;
    return p[0];
}
// expect: (3): & takes an element, a field or a global struct: &p[i], &p->field, &g
