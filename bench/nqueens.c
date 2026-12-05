// recursion with loops: the solutions of 12 queens
int printf(char *format, ...);

int col[16];
int size = 12;
int count = 0;

int safe(int row, int c) {
    for (int r = 0; r < row; r++) {
        int d = col[r] - c;
        if (d == 0 || d == row - r || d == r - row)
            return 0;
    }
    return 1;
}

void place(int row) {
    if (row == size) {
        count++;
        return;
    }
    for (int c = 0; c < size; c++) {
        if (safe(row, c) != 0) {
            col[row] = c;
            place(row + 1);
        }
    }
}

int main() {
    place(0);
    printf("%d queens: %d solutions\n", size, count);
    return 0;
}
