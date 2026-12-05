int main() {
    char *s = "abc\
def";
    return 0;
}
// expect: (2): a \ at the end of a line in a string: a long text is "abc" "def" (the lines one string)
