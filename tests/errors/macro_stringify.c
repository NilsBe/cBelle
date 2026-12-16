#define TEXT(x) #y
char *s = TEXT(a);
int main() {
    return 0;
}
// expect: (2): # in a macro stands in front of a parameter: #define TEXT(x) #x
