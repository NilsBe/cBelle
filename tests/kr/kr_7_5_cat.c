// K&R 7.5: cat: concatenate the files named as arguments (fopen, getc, putc, fclose), standard input without any
#include <stdio.h>

/* filecopy: copy file ifp to file ofp */
void filecopy(FILE *ifp, FILE *ofp) {
    int c;
    while ((c = getc(ifp)) != EOF)
        putc(c, ofp);
}

int main(int argc, char *argv[]) {
    FILE *fp;
    char *prog = argv[0];
    int i;

    if (argc == 1)
        filecopy(stdin, stdout);
    else
        for (i = 1; i < argc; i++) {
            if ((fp = fopen(argv[i], "r")) == NULL) {
                fprintf(stderr, "%s: can't open %s\n", prog, argv[i]);
                printf("-- %s missing --\n", argv[i]);
            } else {
                printf("-- %s --\n", argv[i]);
                filecopy(fp, stdout);
                fclose(fp);
            }
        }
    return 0;
}
