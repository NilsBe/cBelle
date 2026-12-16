struct s {
    unsigned a : 3;
} g = {1};
int main() {
    return 0;
}
// expect: (3): g: a struct with bit fields takes no values in { } (not there yet)
