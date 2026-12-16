int main() {
#pragma resource manifest
    return 0;
}
// expect: (2): #pragma resource stands at the top level, not in a function
