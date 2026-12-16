int main() {
    int x = 1;
    (x + 1) = 5;
    return x;
}
// expect: (3): a value in parentheses is assigned through its chain: (p + 1)->field, (p + 1)[i]
