#define N 0
#if 10 / N
#endif
int main() {
    return 0;
}
// expect: (2): #if: a division by 0
