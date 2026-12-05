// An interpreter for Brainfuck, a language of eight characters: > < move the pointer on a tape of bytes, + - change
// the byte there, . prints it, [ ] loop while it is not zero (, reads a byte; not used here). The program below
// prints "Hello World!"; it is the well-known one of the Wikipedia article.
// expect-output: Hello World!
// expect-output: 906 instructions
#include "console.c"

char tape[300];

// the place of the bracket that matches the one at pc (dir 1: forward from [, -1: back from ])
int match(const char *code, int pc, int dir) {
    int level = 0;
    while (1) {
        if (code[pc] == '[')
            level += dir;
        if (code[pc] == ']')
            level -= dir;
        if (level == 0)
            return pc;
        pc += dir;
    }
    return pc;
}

// runs code; the number of instructions done
int run(const char *code) {
    int pc = 0, p = 0, done = 0;
    while (code[pc] != 0) {
        int c = code[pc];
        if (c == '>')
            p++;
        else if (c == '<')
            p--;
        else if (c == '+')
            tape[p] = (tape[p] + 1) & 255;
        else if (c == '-')
            tape[p] = (tape[p] + 255) & 255;
        else if (c == '.')
            put_char(tape[p]);
        else if (c == '[' && tape[p] == 0)
            pc = match(code, pc, 1);
        else if (c == ']' && tape[p] != 0)
            pc = match(code, pc, -1);
        pc++;
        done++;
    }
    return done;
}

int main() {
    const char *hello =
        "++++++++[>++++[>++>+++>+++>+<<<<-]>+>+>->>+[<]<-]>>.>---.+++++++..+++.>>.<-.<.+++.------.--------."
        ">>+.>++.";
    int n = run(hello);
    print_int(n);
    println(" instructions");
    return 0;
}
