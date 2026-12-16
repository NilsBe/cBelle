struct s {
    char c;
    unsigned a : 3;
};
int main() {
    return 0;
}
// expect: (3): bit fields behind a char or a short: gcc lays them out otherwise on Linux than on Windows (an int field between, or the field an int)
