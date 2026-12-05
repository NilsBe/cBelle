// The towers of Hanoi: move a stack of disks from peg A to peg C, one disk at a time, never a larger one on a smaller
// one. The recursion says it in three lines: move n - 1 disks out of the way, move the largest, move the n - 1 back on
// top. The moves for 3 disks are printed; for 16 disks only their number (2^16 - 1).
// expect-output: move disk 1 from A to C
// expect-output: move disk 2 from A to B
// expect-output: move disk 1 from C to B
// expect-output: move disk 3 from A to C
// expect-output: move disk 1 from B to A
// expect-output: move disk 2 from B to C
// expect-output: move disk 1 from A to C
// expect-output: 3 disks: 7 moves
// expect-output: 16 disks: 65535 moves
#include "console.c"

int moves = 0;
int show = 0;

// n disks from peg from to peg to, peg via to park them
void hanoi(int n, int from, int to, int via) {
    if (n == 0)
        return;
    hanoi(n - 1, from, via, to);
    moves++;
    if (show != 0) {
        print("move disk ");
        print_int(n);
        print(" from ");
        put_char(from);
        print(" to ");
        put_char(to);
        println("");
    }
    hanoi(n - 1, via, to, from);
}

// the moves for n disks, shown or only counted
void solve(int n, int shown) {
    moves = 0;
    show = shown;
    hanoi(n, 'A', 'C', 'B');
    print_int(n);
    print(" disks: ");
    print_int(moves);
    println(" moves");
}

int main() {
    solve(3, 1);
    solve(16, 0);
    return 0;
}
