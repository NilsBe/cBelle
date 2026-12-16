struct n;
struct a {
    struct n inner;
};
int main() {
    return 0;
}
// expect: (3): struct n has no fields here yet (declared ahead: a pointer to it until its fields come)
