#pragma target windows-x64
long x;
int main() {
    return 0;
}
// expect: (2): long alone has 32 bits on Windows and 64 on Linux: write int (32 bits) or long long (64 bits)
