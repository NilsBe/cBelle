typedef int f(int);
int main() {
    return 0;
}
// expect: (1): a typedef of a function is not there (one of a pointer to it: typedef int (*f)(int);)
