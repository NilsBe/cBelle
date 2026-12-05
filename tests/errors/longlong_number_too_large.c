#pragma target windows-x64
long long x = 9223372036854775808;
int main() {
    return 0;
}
// expect: (2): the number is too large for a long long (ULL behind it: unsigned long long)
