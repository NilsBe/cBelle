// Conway's Game of Life on a small board: a cell with two or three living neighbours lives on, an empty one with
// exactly three gets born, every other one is empty in the next generation. A glider starts at the top left; after
// four generations it has the same shape again, one cell further right and down.
// expect-output: generation 0:
// expect-output: .#........
// expect-output: ..#.......
// expect-output: ###.......
// expect-output: ..........
// expect-output: ..........
// expect-output: ..........
// expect-output: generation 4:
// expect-output: ..........
// expect-output: ..#.......
// expect-output: ...#......
// expect-output: .###......
// expect-output: ..........
// expect-output: ..........
#include "console.c"

enum { W = 10, H = 6 };

char grid[60];
char next[60];

// 1 when the cell at x, y lives (outside the board: empty)
int alive(int x, int y) {
    if (x < 0 || y < 0 || x >= W || y >= H)
        return 0;
    return grid[y * W + x];
}

void step() {
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            int n = alive(x - 1, y - 1) + alive(x, y - 1) + alive(x + 1, y - 1) + alive(x - 1, y) + alive(x + 1, y) +
                    alive(x - 1, y + 1) + alive(x, y + 1) + alive(x + 1, y + 1);
            if (n == 3 || (n == 2 && alive(x, y) != 0))
                next[y * W + x] = 1;
            else
                next[y * W + x] = 0;
        }
    }
    for (int i = 0; i < W * H; i++)
        grid[i] = next[i];
}

void show(int generation) {
    print("generation ");
    print_int(generation);
    println(":");
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            if (alive(x, y) != 0)
                put_char('#');
            else
                put_char('.');
        }
        println("");
    }
}

int main() {
    grid[1] = 1;
    grid[W + 2] = 1;
    grid[2 * W] = 1;
    grid[2 * W + 1] = 1;
    grid[2 * W + 2] = 1;
    show(0);
    for (int g = 1; g <= 4; g++)
        step();
    show(4);
    return 0;
}
