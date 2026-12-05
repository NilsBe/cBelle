void nothing() {
}

int main() {
    int x = nothing() ? 1 : 2;
    return x;
}
// expect: (5): a function without a value as a condition
