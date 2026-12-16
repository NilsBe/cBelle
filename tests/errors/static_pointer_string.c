int main() {
    char text[4];
    static char *p = text;
    return 0;
}
// expect: (3): text is no constant (a constant stands above its use)
