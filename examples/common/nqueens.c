// The n queens problem: place n queens on an n x n board so that none attacks another (no two in a row, a column
// or a diagonal). Backtracking: one queen per row, the next row only for a column that is safe, back up when none is.
// The number of solutions for 1 to 8 queens, then the first solution for 8.
// expect-output: 1 queens: 1 solutions
// expect-output: 2 queens: 0 solutions
// expect-output: 3 queens: 0 solutions
// expect-output: 4 queens: 2 solutions
// expect-output: 5 queens: 10 solutions
// expect-output: 6 queens: 4 solutions
// expect-output: 7 queens: 40 solutions
// expect-output: 8 queens: 92 solutions
// expect-output:  Q . . . . . . .
// expect-output:  . . . . Q . . .
// expect-output:  . . . . . . . Q
// expect-output:  . . . . . Q . .
// expect-output:  . . Q . . . . .
// expect-output:  . . . . . . Q .
// expect-output:  . Q . . . . . .
// expect-output:  . . . Q . . . .
#include "console.c"

enum { MAX = 8 };

int col[8];         // the column of the queen of each row
int first[8];       // the first solution found for MAX queens
int size = 0;
int count = 0;

// a queen in row row, column c, is not attacked by those in the rows above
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
        if (count == 0) {
            for (int r = 0; r < size; r++)
                first[r] = col[r];
        }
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
    for (int n = 1; n <= MAX; n++) {
        size = n;
        count = 0;
        place(0);
        print_int(n);
        print(" queens: ");
        print_int(count);
        println(" solutions");
    }
    for (int r = 0; r < MAX; r++) {
        for (int c = 0; c < MAX; c++) {
            if (first[r] == c)
                print(" Q");
            else
                print(" .");
        }
        println("");
    }
    return 0;
}
