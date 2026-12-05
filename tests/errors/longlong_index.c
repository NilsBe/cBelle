#pragma target windows-x64
int a[4];
int main() {
    long long i = 1;
    return a[i];
}
// expect: (5): the index is an int: a long long takes a cast, p[(int)i]
