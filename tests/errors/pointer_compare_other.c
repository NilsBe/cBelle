int arr[4];
unsigned u[2];
int main() {
    int *p = arr;
    unsigned *q = u;
    return p < q;
}
// expect: (6): <: int * with unsigned *
