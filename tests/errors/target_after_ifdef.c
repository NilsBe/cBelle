#ifdef _WIN32
#endif
#pragma target pico
int main() {
    return 0;
}
// expect: (3): #pragma target stands above the first #ifdef (the names it defines depend on the target)
