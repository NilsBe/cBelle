#pragma target windows-x64
int main() {
    long long a = 1;
    int c = 0;
    a = c ? 1 : a;
    return 0;
}
// expect: (5): ?: a number beside a long long: the number with a cast, (long long)1
