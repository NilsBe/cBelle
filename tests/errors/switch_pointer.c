int main() {
    char *s = "abc";
    switch (s) {
    case 0:
        return 1;
    }
    return 0;
}
// expect: (3): switch takes an int or an unsigned, not char *
