// A calculator in reverse Polish notation, as on old HP calculators: "3 4 + 2 *" pushes 3 and 4, + takes both and
// pushes 7, then 2, * gives 14. A small lexer reads numbers and operators, a stack holds the values; no brackets and
// no precedence are needed. Errors (too few values, division by zero) are reported.
// expect-output: 3 4 + 2 *  =  14
// expect-output: 5 1 2 + 4 * + 3 -  =  14
// expect-output: 100 7 / 100 7 % +  =  16
// expect-output: 2 3 4 5 * * *  =  120
// expect-output: 1 +  =  error: the values do not fit the operators
// expect-output: 8 0 /  =  error: division by zero
#include "console.c"

int stack[32];
int depth = 0;
int failed = 0;

void push(int v) {
    stack[depth] = v;
    depth++;
}

int pop() {
    if (depth == 0) {
        failed = 1;
        return 0;
    }
    depth--;
    return stack[depth];
}

// one operator on the two values on top of the stack
void apply(int op) {
    int b = pop(), a = pop();
    if (op == '+')
        push(a + b);
    else if (op == '-')
        push(a - b);
    else if (op == '*')
        push(a * b);
    else if (b == 0)
        failed = 2;
    else if (op == '/')
        push(a / b);
    else
        push(a % b);
}

void calc(const char *expr) {
    depth = 0;
    failed = 0;
    int i = 0;
    while (expr[i] != 0) {
        int c = expr[i];
        if (c >= '0' && c <= '9') {
            int v = 0;
            while (expr[i] >= '0' && expr[i] <= '9') {
                v = v * 10 + expr[i] - '0';
                i++;
            }
            push(v);
        } else {
            if (c == '+' || c == '-' || c == '*' || c == '/' || c == '%')
                apply(c);
            i++;
        }
    }
    print(expr);
    print("  =  ");
    if (failed == 2)
        println("error: division by zero");
    else if (failed == 1 || depth != 1)
        println("error: the values do not fit the operators");
    else {
        print_int(stack[0]);
        println("");
    }
}

int main() {
    calc("3 4 + 2 *");
    calc("5 1 2 + 4 * + 3 -");
    calc("100 7 / 100 7 % +");
    calc("2 3 4 5 * * *");
    calc("1 +");
    calc("8 0 /");
    return 0;
}
