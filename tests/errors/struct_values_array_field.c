struct row {
    int cells[3];
};
struct row r = {1};
int main() {
    return 0;
}
// expect: (4): r: the values of an array in a struct stand in { } (a char array: also a string)
