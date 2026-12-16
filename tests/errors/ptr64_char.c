struct s {
    char __ptr64 c;
};
int main() {
    return 0;
}
// expect: (2): __ptr64 is for a pointer, an int or an unsigned alone: HWND __ptr64 hwnd;
