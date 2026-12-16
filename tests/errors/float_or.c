int main() {
    float f = 1.0f;
    int x = f | 1;
    return x;
}
// expect: (3): |: not for float
