int main() {
    int *p = 0;
    int *q = &p;
    return 0;
}
// expect: (3): &: not for int * (there is no pointer to a pointer)
