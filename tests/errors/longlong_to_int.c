#pragma target windows-x64
int main() {
    long long a = 1;
    int i = a;
    return i;
}
// expect: (4): i: int wanted, long long given
