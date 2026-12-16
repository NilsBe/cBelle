int main() {
    int t[4];
    float f = 1.0f;
    int *p = t + f;
    return *p;
}
// expect: (4): +: a pointer and a float
