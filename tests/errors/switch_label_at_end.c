int main() {
    int x = 1;
    switch (x) {
    case 1:
        x = 2;
    default:
    }
    return x;
}
// expect: (7): a statement after the label (break;)
