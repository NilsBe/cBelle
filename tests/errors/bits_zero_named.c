struct s {
    unsigned a : 0;
};
int main() {
    return 0;
}
// expect: (2): a: a bit field with a name has 1 to 32 bits (: 0 is one without)
