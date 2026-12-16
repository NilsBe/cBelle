#pragma target windows-x64
int main() {
    int a[4];
    long long n = 1;
    int *p = n + a;
    return *p;
}
// expect: (5): +: the pointer first: p + n (int *)
