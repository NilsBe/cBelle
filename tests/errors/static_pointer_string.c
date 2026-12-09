int main() {
    static char *names[] = {"one", "two"};
    return 0;
}
// expect: (2): names: a string as the value of a static pointer is not there yet (at the top level it is)
