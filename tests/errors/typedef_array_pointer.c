typedef int buffer[4];
buffer *p;
int main() {
    int x = p;
    return x;
}
// expect: (4): x: int wanted, int (*)[4] given
