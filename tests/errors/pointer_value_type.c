char a = 1;
int *p = &a;
int main() {
    return 0;
}
// expect: (2): p: int * wanted, char * given
