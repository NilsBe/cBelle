struct s {
    unsigned a : 3;
    char c;
};
int main() {
    return 0;
}
// expect: (3): c: a char or a short right behind bit fields: gcc lays it out otherwise on Linux than on Windows (an int field between, or the field an int)
