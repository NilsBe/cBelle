enum { x = 1 };
int main() {
    {
        int x = 1;
    }
    return x;
}
// expect: (4): x is a name of the top level
