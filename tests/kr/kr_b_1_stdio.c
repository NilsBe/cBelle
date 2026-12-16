// K&R B1: file operations of <stdio.h>: fwrite/fread, fseek/ftell/rewind, fgetpos, sprintf, remove, rename
#include <stdio.h>
#include <string.h>

struct point {
    int x, y;
};

int main() {
    FILE *fp;
    struct point pts[4] = { { 1, 2 }, { 3, 4 }, { -5, 6 }, { 70, 80 } }, p;
    char buf[80];
    int n, i, c;
    long pos;
    fpos_t mark;

    /* binary records with fwrite and fread */
    fp = fopen("kr_tmp_b_1.dat", "wb");
    n = fwrite(pts, sizeof(struct point), 4, fp);
    fclose(fp);
    printf("wrote %d records\n", n);
    fp = fopen("kr_tmp_b_1.dat", "rb");
    fseek(fp, 2L * sizeof(struct point), SEEK_SET);
    fread(&p, sizeof p, 1, fp);
    printf("record 2: %d %d, now at record %ld\n", p.x, p.y, ftell(fp) / (long) sizeof(struct point));
    fseek(fp, -1L * (long) sizeof(struct point), SEEK_END);
    fread(&p, sizeof p, 1, fp);
    printf("last: %d %d\n", p.x, p.y);
    n = fread(&p, sizeof p, 1, fp);
    printf("past end: %d, feof %d\n", n, feof(fp) != 0);
    rewind(fp);
    printf("after rewind: feof %d, ftell %ld\n", feof(fp) != 0, ftell(fp));
    fclose(fp);

    /* text with fprintf, fgetpos/fsetpos, then rename and remove */
    fp = fopen("kr_tmp_b_1.dat", "w");
    for (i = 1; i <= 3; i++)
        fprintf(fp, "line %d: %s\n", i, i == 2 ? "middle" : "edge");
    fclose(fp);
    printf("rename: %d\n", rename("kr_tmp_b_1.dat", "kr_tmp_b_1.txt"));
    printf("old name gone: %d\n", fopen("kr_tmp_b_1.dat", "r") == NULL);
    fp = fopen("kr_tmp_b_1.txt", "r");
    fgets(buf, sizeof buf, fp);
    fgetpos(fp, &mark);
    pos = ftell(fp);
    fgets(buf, sizeof buf, fp);
    printf("second: %s", buf);
    fsetpos(fp, &mark);
    fgets(buf, sizeof buf, fp);
    printf("again at %ld: %s", pos, buf);
    while ((c = fgetc(fp)) != EOF)
        putchar(c);
    fclose(fp);
    fp = fopen("kr_tmp_b_1.txt", "a");
    fputs("appended\n", fp);
    fclose(fp);
    fp = fopen("kr_tmp_b_1.txt", "r");
    n = 0;
    while (fgets(buf, sizeof buf, fp) != NULL)
        n++;
    fclose(fp);
    printf("lines after append: %d\n", n);
    n = remove("kr_tmp_b_1.txt");
    printf("remove: %d, again: %d\n", n == 0, remove("kr_tmp_b_1.txt") == 0);

    /* sprintf and the return value of printf */
    n = sprintf(buf, "%d-%s-%5.2f", 7, "seven", 7.0);
    printf("sprintf %d: [%s]\n", n, buf);
    n = printf("12345\n");
    printf("printf gave %d\n", n);
    return 0;
}
