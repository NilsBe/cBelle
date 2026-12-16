// K&R B5: utility functions of <stdlib.h>: atof, atoi, atol, strtod, strtol, strtoul, qsort, bsearch, abs, div
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int intcmp(const void *a, const void *b) {
    int x = *(const int *) a, y = *(const int *) b;
    return (x > y) - (x < y);
}

struct key {
    char *word;
    int count;
};

int keycmp(const void *a, const void *b) {
    return strcmp(((const struct key *) a)->word, ((const struct key *) b)->word);
}

int main() {
    int v[] = { 42, -7, 19, 0, 88, 3, -50, 19, 7 };
    int n = sizeof v / sizeof v[0], i, want;
    int *found;
    char *end;
    struct key keys[] = { { "while", 1 }, { "auto", 2 }, { "int", 3 }, { "char", 4 }, { "for", 5 } };
    struct key k, *kp;
    div_t q;
    ldiv_t lq;
    long l;
    unsigned long ul;
    double d;

    printf("atof %.3f atoi %d atol %ld\n", atof("  -12.5e1xyz"), atoi("  123abc"), atol("-987654"));
    l = strtol("  -0x1Fz", &end, 16);
    printf("strtol hex %ld rest [%s]\n", l, end);
    l = strtol("0777", &end, 0);
    printf("strtol base 0 octal %ld rest [%s]\n", l, end);
    l = strtol("0x10", NULL, 0);
    printf("strtol base 0 hex %ld\n", l);
    l = strtol("zz", &end, 36);
    printf("strtol base 36 %ld\n", l);
    l = strtol("abc", &end, 10);
    printf("strtol none %ld rest [%s]\n", l, end);
    ul = strtoul("4000000000", &end, 10);
    printf("strtoul %lu\n", ul);
    d = strtod("3.25e-1 rest", &end);
    printf("strtod %.4f rest [%s]\n", d, end);

    qsort(v, n, sizeof v[0], intcmp);
    for (i = 0; i < n; i++)
        printf("%d ", v[i]);
    printf("\n");
    for (want = -50; want <= 100; want += 50) {
        found = (int *) bsearch(&want, v, n, sizeof v[0], intcmp);
        if (found)
            printf("bsearch %d: index %d\n", want, (int) (found - v));
        else
            printf("bsearch %d: not found\n", want);
    }

    qsort(keys, 5, sizeof(struct key), keycmp);
    for (i = 0; i < 5; i++)
        printf("%s=%d ", keys[i].word, keys[i].count);
    printf("\n");
    k.word = "int";
    kp = (struct key *) bsearch(&k, keys, 5, sizeof(struct key), keycmp);
    printf("found %s count %d\n", kp ? kp->word : "-", kp ? kp->count : 0);

    printf("abs %d %d labs %ld\n", abs(-5), abs(5), labs(-100000L));
    q = div(17, 5);
    printf("div 17/5: %d rem %d\n", q.quot, q.rem);
    q = div(-17, 5);
    printf("div -17/5: %d rem %d\n", q.quot, q.rem);
    lq = ldiv(1000000L, 7L);
    printf("ldiv: %ld rem %ld\n", lq.quot, lq.rem);
    printf("getenv missing: %d\n", getenv("KR_SURELY_NOT_SET_42") == NULL);
    return 0;
}
