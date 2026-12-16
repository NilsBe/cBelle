int main() {
    double a = 1.0;
    int x = 3 & a;
    return x;
}
// expect: (3): &: not for double
