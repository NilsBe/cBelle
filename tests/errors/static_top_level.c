int count;

int main() {
    static int count;
    return count;
}
// expect: (4): count is a name of the top level
