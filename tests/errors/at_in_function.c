int main() {
#pragma at 0x10
    return 0;
}
// expect: (2): #pragma at stands at the top level, not in a function
