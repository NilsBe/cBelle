int main() {
    int x = 1;
    {
        int x = 2;
        char x = 3;
    }
    return x;
}
// expect: (5): x is there already
