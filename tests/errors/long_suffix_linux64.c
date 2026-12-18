#pragma target linux-x64
long big = 1000L * 1000L / 0;
int main() {
    return 0;
}
// expect: (2): division by 0
