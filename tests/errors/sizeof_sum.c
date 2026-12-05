int main() {
    int a = 1;
    return sizeof (a + 1);
}
// expect: (3): sizeof takes a variable and its chain, no computation: sizeof(x), sizeof(p[0])
