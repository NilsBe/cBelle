#pragma target linux-x64
int main() {
    long long a = 1;
    int b = 2;
    a = a + b;
    return 0;
}
// expect: (5): +: long long with int (convert one side: (long long)x, (int)x)
