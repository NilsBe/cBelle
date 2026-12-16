// K&R 7.7: line input and output: get_line (getline in the book) over fgets, fputs, the longest line
#include <stdio.h>
#include <string.h>

#define MAXLINE 100

/* getline: read a line, return its length */
int get_line(char *line, int max) {
    if (fgets(line, max, stdin) == NULL)
        return 0;
    else
        return strlen(line);
}

/* own versions as in the book: fgets_own reads with getc, fputs_own writes with putc */
char *fgets_own(char *s, int n, FILE *iop) {
    register int c;
    register char *cs;

    cs = s;
    while (--n > 0 && (c = getc(iop)) != EOF)
        if ((*cs++ = c) == '\n')
            break;
    *cs = '\0';
    return (c == EOF && cs == s) ? NULL : s;
}

int fputs_own(char *s, FILE *iop) {
    int c;
    while ((c = *s++))
        putc(c, iop);
    return ferror(iop) ? EOF : 0;
}

int main() {
    char line[MAXLINE], longest[MAXLINE];
    int len, max = 0, count = 0;
    FILE *fp;

    while ((len = get_line(line, MAXLINE)) > 0) {
        count++;
        printf("%2d %2d: ", count, len);
        fputs(line, stdout);
        if (len > max) {
            max = len;
            strcpy(longest, line);
        }
    }
    printf("lines %d, longest %d: ", count, max);
    fputs(longest, stdout);

    /* the own versions on a file, with a buffer smaller than a line */
    fp = fopen("kr_7_7_fgets.txt", "r");
    if (fp == NULL) {
        printf("no file\n");
        return 0;
    }
    while (fgets_own(line, 12, fp) != NULL) {
        fputs_own("<", stdout);
        fputs_own(line, stdout);
        fputs_own(">\n", stdout);
    }
    fclose(fp);
    return 0;
}
