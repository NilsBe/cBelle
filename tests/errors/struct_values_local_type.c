struct point {
    int x;
    int y;
};
int main() {
    char *s = "x";
    struct point p = {s, 2};
    return 0;
}
// expect: (7): p: int wanted, char * given
