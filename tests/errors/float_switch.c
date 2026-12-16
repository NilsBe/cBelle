int main() {
    double a = 1.0;
    switch (a) {
    case 1: return 1;
    }
    return 0;
}
// expect: (3): switch takes an int or an unsigned, not double
