int arr[4];
char t[4];
int main() {
    int *p = arr;
    char *c = t;
    return c - p;
}
// expect: (6): -: char * with int *
