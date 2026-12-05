int main() {
    int a = 1;
    return sizeof a[0];
}
// expect: (3): a is no pointer: only a pointer or an array takes an index
