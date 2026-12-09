#if '\777' > 0
int x = 1;
#endif
int main() {
    return 0;
}
// expect: (1): an octal escape is at most \377 (one byte)
