#pragma target windows-x64
long long x = 5L;
int main() {
    return 0;
}
// expect: (2): a number takes LL or ULL behind it (long long), not L alone
