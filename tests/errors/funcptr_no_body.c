int ext(int a);
int main() {
    int (*f)(int) = ext;
    return f(1);
}
// expect: (3): ext has no body here: ext(...) calls it (a pointer takes a function of the program)
