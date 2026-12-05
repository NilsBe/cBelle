int main() {
    int x = 1;
    switch (x) {
    case 1:
        int y = 2;
        x = y;
    }
    return x;
}
// expect: (5): a declaration does not follow a label: case 1: { int x = e; ... }
