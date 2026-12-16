int main() {
    int x = 7;
    double m = 3.0;
    x &= m;
    return x;
}
// expect: (4): &: not for double
