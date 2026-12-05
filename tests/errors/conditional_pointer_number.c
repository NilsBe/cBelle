int main() {
    int c = 1;
    char *s = c ? "a" : 5;
    return s[0];
}
// expect: (3): ?: a pointer with a number (a pointer goes with 0 only)
