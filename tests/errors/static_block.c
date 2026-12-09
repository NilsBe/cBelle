int main() {
    {
        static int seen = 1;
    }
    return seen;
}
// expect: (5): seen is not known
