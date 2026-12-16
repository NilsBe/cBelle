signed char *p;
char *q;
int main() {
    q = p;
    return 0;
}
// expect: (4): q: char * wanted, signed char * given
