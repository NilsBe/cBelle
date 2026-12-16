#define TWICE(x) ((x) * 2)
#undef TWICE
int main() {
    return TWICE(1);
}
// expect: (4): TWICE is not known
