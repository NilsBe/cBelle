int main() {
    int x = 1;
    if (x) {
    default:
        x = 2;
    }
    return x;
}
// expect: (4): default outside a switch
