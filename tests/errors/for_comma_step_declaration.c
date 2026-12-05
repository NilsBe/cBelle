int main() {
    int s = 0;
    for (int i = 0; i < 3; i++, int j = 0) s++;
    return s;
}
// expect: (3): a declaration stands in the init of a for, not in its step
