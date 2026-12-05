void nothing() {
}

int main() {
    int x = 0;
    do x++; while (nothing());
    return x;
}
// expect: (6): a function without a value as a condition
