int main() {
    int s = 0, i;
    for (i = 0, int j = 0; i < 3; i++) s++;
    return s;
}
// expect: (3): a declaration stands first in the init of a for: for (int i = 0, j = 0; ...)
