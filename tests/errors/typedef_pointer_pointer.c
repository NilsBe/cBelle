typedef char *LPSTR;
LPSTR *names;
int main() {
    return 0;
}
// expect: (2): a pointer to a pointer is not there (the typedef is a pointer already)
