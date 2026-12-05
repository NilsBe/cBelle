// Runs: how often this program has run, kept in a file on the board. At each start it reads the number in the file
// runs.txt, counts one more and writes it back; the file stays when the board is switched off. The same source for
// every board (no line #pragma target): file_size, file_read and file_write of console.c use the file system of the
// console of the board. Run it (F9) a few times, or upload it in the Board Manager and type "runs" in the
// console. "cat runs.txt" in the console shows the file, "rm runs.txt" starts the count again. On Windows runs.txt is
// in the current folder.
// expect-output: runs.txt is not there yet: this is the first run.
// expect-output: This program has run 1 time(s); runs.txt now has 1 bytes.

#include "console.c"

char text[16];

// the number at the start of t (its digits), 0 if there are none
int number(char *t) {
    int n = 0;
    int i = 0;
    while (t[i] >= '0' && t[i] <= '9') {
        n = n * 10 + (t[i] - '0');
        i++;
    }
    return n;
}

// n (0 or more) as digits into t, a 0 behind them: how many digits
int digits_of(int n, char *t) {
    int k = 1;
    int m = n;
    while (m >= 10) {
        m = m / 10;
        k++;
    }
    t[k] = 0;
    for (int i = 0; i < k; i++) {
        t[k - 1 - i] = '0' + n % 10;
        n = n / 10;
    }
    return k;
}

int main() {
    int runs = 0;
    int size = file_size("runs.txt");
    if (size < 0) {
        println("runs.txt is not there yet: this is the first run.");
    } else {
        int got = file_read("runs.txt", text, 0, 15);
        if (got > 0) {
            text[got] = 0;
            runs = number(text);
        }
    }
    runs++;
    int k = digits_of(runs, text);
    int r = file_write("runs.txt", text, k);
    if (r != 0) {
        print("runs.txt could not be written (file_write: ");
        print_int(r);
        println("; -5: no file system: type format in the console)");
        return 0;
    }
    print("This program has run ");
    print_int(runs);
    print(" time(s); runs.txt now has ");
    print_int(file_size("runs.txt"));
    println(" bytes.");
    return 0;
}
