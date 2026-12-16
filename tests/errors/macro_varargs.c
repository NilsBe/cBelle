#define LOG(f, g, ...) f(g, __VA_ARGS__)
int main() {
    LOG(1);
    return 0;
}
// expect: (3): LOG: 2 or more arguments wanted, 1 given
