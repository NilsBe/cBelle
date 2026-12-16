// K&R 6.6: table lookup, a hash table of struct nlist with hash, lookup, install and undef
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define HASHSIZE 101

struct nlist {
    struct nlist *next;
    char *name;
    char *defn;
};

static struct nlist *hashtab[HASHSIZE];

unsigned hash(char *s) {
    unsigned hashval;
    for (hashval = 0; *s != '\0'; s++)
        hashval = *s + 31 * hashval;
    return hashval % HASHSIZE;
}

struct nlist *lookup(char *s) {
    struct nlist *np;
    for (np = hashtab[hash(s)]; np != NULL; np = np->next)
        if (strcmp(s, np->name) == 0)
            return np;
    return NULL;
}

char *dupstr(char *s) {
    char *p = (char *)malloc(strlen(s) + 1);
    if (p != NULL)
        strcpy(p, s);
    return p;
}

struct nlist *install(char *name, char *defn) {
    struct nlist *np;
    unsigned hashval;

    if ((np = lookup(name)) == NULL) {
        np = (struct nlist *)malloc(sizeof(*np));
        if (np == NULL || (np->name = dupstr(name)) == NULL)
            return NULL;
        hashval = hash(name);
        np->next = hashtab[hashval];
        hashtab[hashval] = np;
    } else
        free((void *)np->defn);
    if ((np->defn = dupstr(defn)) == NULL)
        return NULL;
    return np;
}

void undef(char *name) {
    struct nlist **pp, *np;
    for (pp = &hashtab[hash(name)]; (np = *pp) != NULL; pp = &np->next)
        if (strcmp(np->name, name) == 0) {
            *pp = np->next;
            free(np->name);
            free(np->defn);
            free(np);
            return;
        }
}

void show(char *name) {
    struct nlist *np = lookup(name);
    printf("%-8s %s\n", name, np ? np->defn : "(undefined)");
}

int main() {
    int i, used = 0;
    char key[20];

    printf("%u %u %u\n", hash("IN"), hash("OUT"), hash("MAXLINE"));
    install("IN", "1");
    install("OUT", "0");
    install("MAXLINE", "1000");
    install("NAME", "\"cbelle\"");
    show("IN");
    show("MAXLINE");
    show("NAME");
    show("OTHER");
    install("IN", "42");
    show("IN");
    undef("OUT");
    show("OUT");
    for (i = 0; i < 300; i++) {
        sprintf(key, "k%d", i);
        install(key, key + 1);
    }
    for (i = 0; i < HASHSIZE; i++)
        if (hashtab[i] != NULL)
            used++;
    printf("%d buckets used\n", used);
    show("k123");
    show("k299");
    show("k300");
    return 0;
}
