int f() {
    return 1;
}
// expect: (1): the program needs int main(), int main(int argc, char **argv) or void main() (the value is the exit code, else 0)
