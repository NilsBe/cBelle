struct a {
    int kind;
    union {
        int i;
        char c;
    };
};
int main() {
    return 0;
}
// expect: (6): a struct in a struct takes a name for its field: union { int i; char c[4]; } u; (one without a name, as C11 has it, is not there)
