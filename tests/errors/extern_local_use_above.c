int f() {
    return later;
}
int g() {
    extern int later;
    return later;
}
int later = 1;
int main() {
    return f() + g();
}
// expect: (2): later is declared below: its declaration comes first
