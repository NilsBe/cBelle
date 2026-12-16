#define LOG(..., f) f
int main() {
    return 0;
}
// expect: (1): ... is the last parameter of a macro: #define LOG(f, ...)
