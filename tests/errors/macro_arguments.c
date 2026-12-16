#define MAX(a, b) ((a) > (b) ? (a) : (b))
int main() {
    return MAX(1, 2, 3);
}
// expect: (3): MAX: 2 arguments wanted, 3 given
