// K&R 5.9: pointers versus multi-dimensional arrays, an array of pointers and a two-dimensional char array
#include <stdio.h>
#include <string.h>

char *name[] = { "Illegal month", "Jan", "Feb", "Mar" };
char aname[][15] = { "Illegal month", "Jan", "Feb", "Mar" };

int main() {
    int a[10][20];
    int *b[10];
    int row0[20], row1[20];
    int i, j;

    for (i = 0; i < 10; i++)
        for (j = 0; j < 20; j++)
            a[i][j] = i * 100 + j;
    for (j = 0; j < 20; j++) {
        row0[j] = -j;
        row1[j] = j * j;
    }
    b[0] = row0;
    b[1] = row1;
    b[2] = a[3];
    printf("%d %d\n", a[3][4], b[2][4]);
    printf("%d %d\n", b[0][5], b[1][5]);
    printf("%d\n", *(*(a + 2) + 7));
    printf("%d\n", (int)(sizeof a / sizeof a[0]));
    printf("%d\n", (int)sizeof aname);
    printf("%d\n", (int)sizeof aname[1]);
    for (i = 0; i < 4; i++)
        printf("%-14s|%-14s|%d\n", name[i], aname[i], (int)strlen(aname[i]));
    aname[2][0] = 'f';
    printf("%s %c\n", aname[2], name[3][2]);
    return 0;
}
