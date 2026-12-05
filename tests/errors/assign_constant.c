enum { A = 1 };
int main() {
    A = 2;
    return 0;
}
// expect: (3): A cannot be assigned (a constant, an array or a function)
