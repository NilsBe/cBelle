// K&R 7.8: storage management (malloc, calloc, free), mathematical functions and rand with srand
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

struct item {
    int key;
    char name[12];
    struct item *next;
};

int main() {
    int *ip, i, n, ok;
    struct item *head = NULL, *q, *next;
    char *words[] = { "one", "two", "three", "four" };
    double r;

    /* calloc gives zeroed storage */
    ip = (int *) calloc(10, sizeof(int));
    ok = 1;
    for (i = 0; i < 10; i++)
        if (ip[i] != 0)
            ok = 0;
    printf("calloc zero: %d\n", ok);
    for (i = 0; i < 10; i++)
        ip[i] = i * i;
    ip = (int *) realloc(ip, 20 * sizeof(int));
    for (i = 10; i < 20; i++)
        ip[i] = i * i;
    printf("squares: %d %d %d\n", ip[3], ip[9], ip[19]);
    free(ip);

    /* a list built with malloc, freed the way the book shows: take next before free */
    for (i = 0; i < 4; i++) {
        q = (struct item *) malloc(sizeof(struct item));
        q->key = i;
        strcpy(q->name, words[i]);
        q->next = head;
        head = q;
    }
    for (q = head; q != NULL; q = next) {
        next = q->next;
        printf("%d %s\n", q->key, q->name);
        free(q);
    }

    /* math functions */
    printf("sin %.6f cos %.6f atan2 %.6f\n", sin(1.0), cos(1.0), atan2(1.0, 2.0));
    printf("exp %.6f log %.6f log10 %.6f\n", exp(1.5), log(10.0), log10(2000.0));
    printf("pow %.6f sqrt %.6f fabs %.2f\n", pow(2.0, 0.5), sqrt(144.0), fabs(-3.25));
    printf("floor %.1f ceil %.1f fmod %.2f\n", floor(-2.5), ceil(-2.5), fmod(7.5, 2.0));

    /* rand: only properties, not the numbers of one library */
    srand(1);
    ok = 1;
    for (i = 0; i < 1000; i++) {
        n = rand();
        if (n < 0 || n > RAND_MAX)
            ok = 0;
    }
    printf("rand in range: %d, RAND_MAX at least 32767: %d\n", ok, RAND_MAX >= 32767);
    srand(7);
    n = rand();
    srand(7);
    printf("same seed same number: %d\n", rand() == n);
    r = (double) rand() / ((double) RAND_MAX + 1.0);
    printf("fraction in [0,1): %d\n", r >= 0.0 && r < 1.0);
    return 0;
}
