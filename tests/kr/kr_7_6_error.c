// K&R 7.6: error handling: messages to stderr, ferror and exit with a status
#include <stdio.h>
#include <stdlib.h>

int copyfile(char *name) {
    FILE *fp;
    int c, n = 0;

    if ((fp = fopen(name, "r")) == NULL) {
        fprintf(stderr, "error: can't open %s\n", name);
        return -1;
    }
    while ((c = getc(fp)) != EOF) {
        putc(c, stdout);
        n++;
    }
    if (ferror(fp)) {
        fprintf(stderr, "error: reading %s\n", name);
        fclose(fp);
        return -1;
    }
    fclose(fp);
    return n;
}

int main() {
    int n, failed = 0;

    n = copyfile("kr_7_6_error.txt");
    printf("copied %d characters\n", n);
    if (copyfile("kr_7_6_absent.txt") < 0) {
        printf("one file was missing\n");
        failed++;
    }
    fprintf(stderr, "this line goes only to stderr\n");
    if (ferror(stdout)) {
        fprintf(stderr, "error writing stdout\n");
        exit(2);
    }
    printf("%d failure(s)\n", failed);
    exit(0);
}
