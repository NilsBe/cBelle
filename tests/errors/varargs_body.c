int f(int a, ...) {
    return a;
}
int main() {
    return 0;
}
// expect: (1): f has a body: ... only for a function of a DLL (cdecl)
