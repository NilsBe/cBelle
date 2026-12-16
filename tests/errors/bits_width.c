struct s {
    unsigned a : 33;
};
int main() {
    return 0;
}
// expect: (2): a bit field has 0 to 32 bits
