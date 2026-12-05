int table[4];

int main() {
    int c = 1;
    char *s = "a";
    int *p = table;
    char *r = c ? s : p;
    return r[0];
}
// expect: (7): ?: char * with int *
