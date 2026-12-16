char text[4];
int main() {
    void *p = text;
    p = p + 1;
    return 0;
}
// expect: (4): void * points to nothing known: convert it first, (char *)p or (int *)p, or assign it to such a pointer
