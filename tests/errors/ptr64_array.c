struct s {
    int *__ptr64 p[2];
};
int main() {
    return 0;
}
// expect: (2): __ptr64 is for a pointer, an int or an unsigned alone: HWND __ptr64 hwnd;
