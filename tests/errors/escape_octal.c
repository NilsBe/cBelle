char *p = "\400";
int main() {
    return 0;
}
// expect: (1): an octal escape is at most \377 (one byte)
