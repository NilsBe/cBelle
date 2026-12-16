// K&R 5.11: pointers to functions, sort lines with strcmp or numcmp (-n) through int (*)(void *, void *)
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAXLINES 100
#define MAXLEN 100

char *lineptr[MAXLINES];
char store[MAXLINES][MAXLEN];

int getline_(char *s, int lim) {
    int c, i;
    for (i = 0; i < lim - 1 && (c = getchar()) != EOF && c != '\n'; ++i)
        s[i] = c;
    if (c == '\n')
        s[i++] = c;
    s[i] = '\0';
    return i;
}

int readlines(char *lineptr[], int maxlines) {
    int len, nlines = 0;
    while (nlines < maxlines && (len = getline_(store[nlines], MAXLEN)) > 0) {
        store[nlines][len - 1] = '\0';
        lineptr[nlines] = store[nlines];
        nlines++;
    }
    return nlines;
}

void writelines(char *lineptr[], int nlines) {
    int i;
    for (i = 0; i < nlines; i++)
        printf("%s\n", lineptr[i]);
}

int numcmp(char *s1, char *s2) {
    double v1, v2;
    v1 = atof(s1);
    v2 = atof(s2);
    if (v1 < v2)
        return -1;
    else if (v1 > v2)
        return 1;
    return 0;
}

void swap(void *v[], int i, int j) {
    void *temp;
    temp = v[i];
    v[i] = v[j];
    v[j] = temp;
}

void qsort_(void *v[], int left, int right, int (*comp)(void *, void *)) {
    int i, last;
    if (left >= right)
        return;
    swap(v, left, (left + right) / 2);
    last = left;
    for (i = left + 1; i <= right; i++)
        if ((*comp)(v[i], v[left]) < 0)
            swap(v, ++last, i);
    swap(v, left, last);
    qsort_(v, left, last - 1, comp);
    qsort_(v, last + 1, right, comp);
}

int main(int argc, char *argv[]) {
    int nlines, numeric = 0;
    int n2;
    char *copy[MAXLINES];

    if (argc > 1 && strcmp(argv[1], "-n") == 0)
        numeric = 1;
    nlines = readlines(lineptr, MAXLINES);
    for (n2 = 0; n2 < nlines; n2++)
        copy[n2] = lineptr[n2];
    qsort_((void **)lineptr, 0, nlines - 1, numeric ? (int (*)(void *, void *))numcmp : (int (*)(void *, void *))strcmp);
    writelines(lineptr, nlines);
    printf("--\n");
    qsort_((void **)copy, 0, nlines - 1, numeric ? (int (*)(void *, void *))strcmp : (int (*)(void *, void *))numcmp);
    writelines(copy, nlines);
    return 0;
}
