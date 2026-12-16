struct point {
    int x;
    int y;
};
struct point p = 5;
int main() {
    return 0;
}
// expect: (5): the values of a struct stand in { }: struct p g = {1, 2};
