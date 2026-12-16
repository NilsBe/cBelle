int main() {
    char *s = "a";
    int x = +s;
    return x;
}
// expect: (3): +: not for char *
