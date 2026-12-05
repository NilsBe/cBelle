int f() {
    return 1;
}

int main() {
    return sizeof f;
}
// expect: (6): f is a function: sizeof takes a variable
