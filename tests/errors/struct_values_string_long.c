struct name {
    char text[4];
};
struct name n = {"abcde"};
int main() {
    return 0;
}
// expect: (4): n: the string is longer than the array
