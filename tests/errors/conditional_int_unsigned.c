int main() {
    int c = 1, a = 2;
    unsigned u = 3;
    unsigned r = c ? a : u;
    return (int)r;
}
// expect: (4): ?: int with unsigned (convert one side: (unsigned)x, (int)x)
