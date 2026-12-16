int main() {
    {
        typedef unsigned U;
        U u = 1;
    }
    U v = 2;
    return 0;
}
// expect: (6): U is not known
