enum { A = 1 / 0 };
int main() {
    return 0;
}
// expect: (1): division by 0
