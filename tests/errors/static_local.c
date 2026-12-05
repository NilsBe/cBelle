int main() {
    static int calls = 0;
    return calls;
}
// expect: (2): static in a function is not there (a variable that keeps its value: a global above the function)
