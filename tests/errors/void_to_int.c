int main() {
    void *p = 0;
    int n = p;
    return n;
}
// expect: (3): n: int wanted, void * given
