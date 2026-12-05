void nothing() {
}

int main() {
    int c = 1;
    int x = c ? nothing() : 1;
    return x;
}
// expect: (6): ?: a function without a value on one side
