int main() {
    int calls = 0;
    static int calls = 1;
    return calls;
}
// expect: (3): calls is there already
