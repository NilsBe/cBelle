#pragma import user32.dll
int f(int a);
#pragma import gdi32.dll
int f(int a);
int main() {
    return 0;
}
// expect: (4): f is declared in another way above
