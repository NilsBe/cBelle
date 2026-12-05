#pragma target windows-x64
int main() {
    long long a = 1;
    switch (a) {
    case 1: return 1;
    }
    return 0;
}
// expect: (4): switch takes an int or an unsigned, not long long
