int main() {
    float n = 2.0f;
    int x = 1 >> n;
    return x;
}
// expect: (3): >>: not for float
