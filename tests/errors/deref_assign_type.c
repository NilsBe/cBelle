int arr[4];
int main() {
    int *p = arr;
    *p = "x";
    return 0;
}
// expect: (4): *p: int wanted, char * given
