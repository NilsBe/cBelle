struct s {
    int m[2][3];
};
int main() {
    return 0;
}
// expect: (2): an array of more dimensions is not a field yet: int m[12], m[i * 4 + j]
