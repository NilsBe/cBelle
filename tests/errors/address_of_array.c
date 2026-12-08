int main() {
    int a[3];
    int *p = &a;
    return 0;
}
// expect: (3): a is an array: its name is the address already (a, &a[i])
