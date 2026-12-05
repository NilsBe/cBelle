int main() {
    int x = 1;
    switch (x) {
    default:
        x = 2;
        break;
    default:
        x = 3;
    }
    return x;
}
// expect: (7): default is there twice in a switch
