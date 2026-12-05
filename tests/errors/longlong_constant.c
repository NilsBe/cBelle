#pragma target windows-x64
enum { BIG = 0x100000000 };
int main() {
    return 0;
}
// expect: (2): a number of 64 bits in a constant (a constant is an int)
