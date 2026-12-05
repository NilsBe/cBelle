int main() {
    int x = 1, y = 1;
    switch (x) {
    case y:
        x = 2;
    }
    return x;
}
// expect: (4): y is no constant (a constant stands above its use)
