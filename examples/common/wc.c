// Counting lines, words and characters, as the program wc of Unix does: a word is a run of characters that are not
// blank, tab or line end. Without an argument it counts a text of its own; with one (on the PC, or "wc name" in the
// console of a board) it counts that file.
// expect-output: 4 lines, 22 words, 113 characters: the text of the program
#include "console.c"

char buf[16384];

void count(const char *what, const char *text, int n) {
    int lines = 0, words = 0, in_word = 0;
    for (int i = 0; i < n; i++) {
        int c = text[i];
        if (c == '\n')
            lines++;
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
            in_word = 0;
        else if (in_word == 0) {
            in_word = 1;
            words++;
        }
    }
    print_int(lines);
    print(" lines, ");
    print_int(words);
    print(" words, ");
    print_int(n);
    print(" characters: ");
    println(what);
}

int length(const char *s) {
    int n = 0;
    while (s[n] != 0)
        n++;
    return n;
}

int main() {
    const char *name = args();
    if (name[0] != 0) {
        int n = file_read(name, buf, 0, 16384);
        if (n < 0) {
            print("cannot read ");
            println(name);
            exit(1);
        }
        count(name, buf, n);
        return 0;
    }
    const char *text = "Twinkle, twinkle, little star,\n"
                 "How I wonder what you are!\n"
                 "Up above the world so high,\n"
                 "Like a diamond in the sky.\n";
    count("the text of the program", text, length(text));
    return 0;
}
