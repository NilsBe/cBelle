// cBelle: arrays of more dimensions (plan_sprache.md B4) on every target, with the console functions all have: global,
// local and static, with values in { } and flat, an open first size, rows as pointers, parameters int m[][4], sizeof,
// arrays of chars, shorts and structs; the name as a pointer to its rows, *(*(a + 2) + 7) (K&R 5.9). Each line is a
// check; gcc -m32 -funsigned-char -fwrapv prints the same lines (matrix_test.out).
#include "console.c"

void show(char *tag, int a, int b) {
    print(tag);
    print(" ");
    print_int(a);
    print(" ");
    print_int(b);
    println("");
}

int grid[3][4];
int ident[3][3] = {{1}, {0, 1}, {0, 0, 1}};
int flat[2][3] = {1, 2, 3, 4, 5};
unsigned rows[][2] = {{7, 8}, {9}, {10, 11}};
char names[3][6] = {"one", "two", "three"};
short cube[2][3][4];
int deep[2][2][2] = {{{1, 2}, {3, 4}}, {{5, 6}, {7, 8}}};
char *words[2][2] = {{"a", "b"}, {"c", "d"}};

struct point {
    int x, y;
};
struct point pts[2][3];

int sum_rows(int m[][4], int n) {
    int s = 0;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < 4; j++)
            s += m[i][j] * (i + 1);
    return s;
}

int trace(int m[3][3]) {
    return m[0][0] + m[1][1] + m[2][2];
}

int row_sum(int *row, int n) {
    int s = 0;
    for (int i = 0; i < n; i++)
        s += row[i];
    return s;
}

int first(int a[]) {
    return a[0] + a[1];
}

void print_name(char s[]) {
    println(s);
}

// row r of m through the pointer to the rows: *(m + r), m + r a pointer to row r
int row_total(int m[][4], int r) {
    int s = 0;
    for (int j = 0; j < 4; j++)
        s += (*(m + r))[j];
    return s;
}

int counter() {
    static int seen[2][2];
    seen[1][1]++;
    return seen[1][1];
}

int main() {
    // fill and read a global matrix
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 4; j++)
            grid[i][j] = i * 10 + j;
    show("grid", grid[2][3], grid[1][0]);
    show("sum_rows", sum_rows(grid, 3), sum_rows(grid, 1));
    grid[1][2] += 100;
    grid[0][1]++;
    show("+= ++", grid[1][2], grid[0][1]);
    int *p = &grid[2][1];
    show("&grid", *p, p[1]);
    show("row", row_sum(grid[1], 4), row_sum(grid[2], 2));
    show("first", first(grid[2]), first(&grid[0][2]));

    // values
    show("ident", trace(ident), ident[1][0] + ident[2][1]);
    show("flat", flat[1][1], flat[1][2]);
    show("rows", rows[1][0], rows[1][1]);
    show("rows 2", rows[2][1], sizeof(rows) / sizeof(rows[0]));
    print_name(names[0]);
    print_name(names[2]);
    show("names", names[1][1], names[2][5]);
    show("deep", deep[1][0][1], deep[0][1][0]);
    println(words[1][0]);

    // sizeof
    show("sizeof grid", sizeof(grid), sizeof(grid[0]));
    show("sizeof cube", sizeof(cube), sizeof(cube[1]));
    show("sizeof cube[1][2]", sizeof(cube[1][2]), sizeof(cube[1][2][3]));
    show("sizeof names", sizeof names, sizeof names[1]);

    // three dimensions of shorts
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 3; j++)
            for (int k = 0; k < 4; k++)
                cube[i][j][k] = (i * 100 + j * 10 + k) * -100;
    show("cube", cube[1][2][3], cube[0][1][2]);
    short *q = cube[1][1];
    show("cube row", q[0], q[3]);

    // structs
    pts[1][2].x = 5;
    pts[1][2].y = 6;
    pts[0][1].x = 7;
    struct point *r = &pts[1][0];
    show("pts", pts[1][2].x + pts[1][2].y, r[2].y);
    show("pts row", pts[0][1].x, sizeof(pts[1]));

    // locals
    int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
    int n[][2] = {{grid[0][0], grid[1][1]}, {m[1][2] * 2}};
    show("local", m[1][1], m[0][2]);
    show("local open", n[0][1], n[1][0] + n[1][1]);
    char board[3][3];
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            board[i][j] = '.';
    board[1][1] = 'X';
    board[2][0] = 'O';
    show("board", board[1][1], board[2][0] + board[0][0]);
    char text[2][4] = {"ab", "cde"};
    print_name(text[1]);
    show("static", counter() + counter(), 0);
    int i = 1, j = 2;
    m[i][j] = m[i - 1][j - 1] * 10;
    show("index", m[1][2], m[i][j - 2]);

    // the name as a pointer to its rows (K&R 5.9): a + 2 steps over two rows, *(a + 2) is that row
    show("*(*(grid + 2) + 3)", *(*(grid + 2) + 3), **grid);
    show("(grid + 1)[1][2]", (grid + 1)[1][2], (*(grid + 1))[2]);
    show("row_total", row_total(grid, 2), row_total(grid + 1, 1));
    show("rows apart", (grid + 3) - grid, (char *)(grid + 1) - (char *)grid);
    show("deep", *(*(*(deep + 1) + 1) + 0), (*(deep[1] + 1))[1]);
    show("deep apart", (char *)(deep + 1) - (char *)deep, (char *)(deep[0] + 1) - (char *)deep[0]);
    show("cube", *(*(*(cube + 1) + 2) + 3), sizeof(*cube));
    show("sizeof *", sizeof(*grid), sizeof(**grid));
    print_name(*(names + 2));
    print_name(*(names + 1) + 1);
    show("pts", (*(pts + 1) + 2)->x, (*(pts + 1))[2].y);
    *(*(grid + 1) + 3) = -7;
    (*(grid + 2))[0] = -8;
    (*(grid + 2))[0] *= 2;
    show("store", grid[1][3], grid[2][0]);
    int *g2 = *(grid + 2);
    show("*(grid + 2)", g2[1], *(grid + 1) == grid[1]);
    show("&grid[1]", (&grid[1])[1][1], &grid[1] == grid + 1);
    return 0;
}
