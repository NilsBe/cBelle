struct s {
    int x;
    unsigned x;
};
int main() {
    return 0;
}
// expect: (3): x is a field of the struct already
