// cBelle: int main(int argc, char **argv) (plan_sprache.md B2). check.cmd and check.sh run it with the arguments
// one two three; gcc -m32 prints the same lines (argv_test.out). argv[0] differs (the path of the program): only
// whether it is there counts.
#include "console.c"

int length(char *s) {
    int n = 0;
    while (s[n])
        n++;
    return n;
}

int main(int argc, char **argv) {
    print("argc ");
    print_int(argc);
    println("");
    print("argv[0] there ");
    print_int(argv[0] != 0 && length(argv[0]) > 0);
    println("");
    for (int i = 1; i < argc; i++) {
        print("argv[");
        print_int(i);
        print("] ");
        println(argv[i]);
    }
    print("argv[argc] == 0 ");
    print_int(argv[argc] == 0);
    println("");
    char **p = argv + 1;
    while (*p) {
        print(*p);
        p++;
        if (*p)
            print(" ");
    }
    println("");
    return argc - 1;
}
