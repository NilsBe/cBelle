// K&R 7.4: formatted input with sscanf: dates in the forms "25 Dec 1988" and "12/25/1988", and scanf of mixed input
#include <stdio.h>

void parse(char *line) {
    int day, month, year;
    char monthname[20];

    if (sscanf(line, "%d %s %d", &day, monthname, &year) == 3)
        printf("valid: day %d month %s year %d\n", day, monthname, year);
    else if (sscanf(line, "%d/%d/%d", &month, &day, &year) == 3)
        printf("valid: month %d day %d year %d\n", month, day, year);
    else
        printf("invalid: %s\n", line);
}

int main() {
    int a, b, n;
    unsigned int h;
    char word[16], c;
    float f;
    double d;

    parse("25 Dec 1988");
    parse("12/25/1988");
    parse("1/2/3");
    parse("seventh of May");

    n = sscanf("  17 abc 0x1F 2.5 3.75e1 Z", "%d %s %x %f %lf %c", &a, word, &h, &f, &d, &c);
    printf("%d fields: %d %s %u %.2f %.2f %c\n", n, a, word, h, f, d, c);
    n = sscanf("12:34", "%d:%d", &a, &b);
    printf("%d fields: %d %d\n", n, a, b);
    n = sscanf("abcdefgh", "%3s", word);
    printf("%d fields: %s\n", n, word);
    n = sscanf("", "%d", &a);
    printf("empty: %d\n", n);
    return 0;
}
