int main() {
    enum { A, B } x = A;
    return x;
}
// expect: (2): an enum is declared at the top level
