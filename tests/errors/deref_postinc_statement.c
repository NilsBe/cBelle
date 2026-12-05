int main() {
    char *s = "ab";
    *s++;
    return 0;
}
// expect: (3): *p++ is *(p++), and ++ is a statement: *p, then p++;
