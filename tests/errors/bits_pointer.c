struct s {
    int *p : 3;
};
int main() {
    return 0;
}
// expect: (2): a bit field is an int or an unsigned: unsigned flags : 3;
