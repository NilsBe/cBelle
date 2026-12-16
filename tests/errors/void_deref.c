int a;
int main() {
    void *p = &a;
    return *p;
}
// expect: (4): void * points to nothing known: convert it first, (char *)p or (int *)p, or assign it to such a pointer
