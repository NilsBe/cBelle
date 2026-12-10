struct p { int x, y; };
int ext(struct p a);
int main() {
    struct p q;
    return ext(q);
}
// expect: (2): ext: a struct as a parameter or value only of a function of the program (with a body, without ...)
