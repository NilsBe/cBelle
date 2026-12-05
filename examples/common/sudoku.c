// A sudoku solver by backtracking: the first empty cell gets the smallest digit its row, its column and its 3 x 3 box
// do not have yet, then the next cell; when no digit fits, back to the cell before and its next digit. The puzzle is
// the one of the Wikipedia article on sudoku.
// expect-output: 5 3 4 | 6 7 8 | 9 1 2
// expect-output: 6 7 2 | 1 9 5 | 3 4 8
// expect-output: 1 9 8 | 3 4 2 | 5 6 7
// expect-output: ------+-------+------
// expect-output: 8 5 9 | 7 6 1 | 4 2 3
// expect-output: 4 2 6 | 8 5 3 | 7 9 1
// expect-output: 7 1 3 | 9 2 4 | 8 5 6
// expect-output: ------+-------+------
// expect-output: 9 6 1 | 5 3 7 | 2 8 4
// expect-output: 2 8 7 | 4 1 9 | 6 3 5
// expect-output: 3 4 5 | 2 8 6 | 1 7 9
// expect-output: 4208 digits tried
#include "console.c"

int cell[81];
int tries = 0;

// digit d may go into cell i
int fits(int i, int d) {
    int row = i / 9, col = i % 9;
    int box = (row / 3) * 27 + (col / 3) * 3;
    for (int k = 0; k < 9; k++) {
        if (cell[row * 9 + k] == d || cell[k * 9 + col] == d)
            return 0;
        if (cell[box + (k / 3) * 9 + k % 3] == d)
            return 0;
    }
    return 1;
}

// fills the empty cells from i on; 1 when it worked
int solve(int i) {
    while (i < 81 && cell[i] != 0)
        i++;
    if (i == 81)
        return 1;
    for (int d = 1; d <= 9; d++) {
        if (fits(i, d) != 0) {
            cell[i] = d;
            tries++;
            if (solve(i + 1) != 0)
                return 1;
        }
    }
    cell[i] = 0;
    return 0;
}

void show() {
    for (int r = 0; r < 9; r++) {
        if (r == 3 || r == 6)
            println("------+-------+------");
        for (int c = 0; c < 9; c++) {
            if (c == 3 || c == 6)
                print("| ");
            put_char('0' + cell[r * 9 + c]);
            if (c < 8)
                put_char(' ');
        }
        println("");
    }
}

int main() {
    const char *puzzle = "530070000600195000098000060800060003400803001700020006060000280000419005000080079";
    for (int i = 0; i < 81; i++)
        cell[i] = puzzle[i] - '0';
    if (solve(0) != 0)
        show();
    else
        println("no solution");
    print_int(tries);
    println(" digits tried");
    return 0;
}
