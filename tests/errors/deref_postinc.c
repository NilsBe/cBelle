int main() {
    char *s = "ab";
    int c = *s++;
    return c;
}
// expect: (3): *p++ is *(p++), and ++ is a statement: *p, then p++;
