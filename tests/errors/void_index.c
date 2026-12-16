int a[2];
int main() {
    void *p = a;
    return p[1];
}
// expect: (4): void * points to nothing known: convert it first, (char *)p or (int *)p, or assign it to such a pointer
