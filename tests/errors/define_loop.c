#define FIRST SECOND
#define SECOND FIRST
int main() {
    return FIRST;
}
// expect: (4): a #define whose value leads back to its name
