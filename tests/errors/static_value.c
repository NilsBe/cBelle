int next(int n) {
    static int last = n;
    return last;
}

int main() {
    return next(1);
}
// expect: (2): n is no constant (a constant stands above its use)
