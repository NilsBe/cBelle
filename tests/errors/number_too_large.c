#pragma target esp32
int x = 2147483648;
int main() {
    return 0;
}
// expect: (2): the number is too large for an int
