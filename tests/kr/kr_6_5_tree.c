// K&R 6.5: self-referential structures, count the words of stdin in a binary tree (talloc, strdup, malloc)
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

#define MAXWORD 100

struct tnode {
    char *word;
    int count;
    struct tnode *left;
    struct tnode *right;
};

struct tnode *addtree(struct tnode *, char *);
void treeprint(struct tnode *);
int getword(char *, int);

struct tnode *talloc(void) {
    return (struct tnode *)malloc(sizeof(struct tnode));
}

char *strdup_(char *s) {
    char *p;
    p = (char *)malloc(strlen(s) + 1);
    if (p != NULL)
        strcpy(p, s);
    return p;
}

struct tnode *addtree(struct tnode *p, char *w) {
    int cond;
    if (p == NULL) {
        p = talloc();
        p->word = strdup_(w);
        p->count = 1;
        p->left = p->right = NULL;
    } else if ((cond = strcmp(w, p->word)) == 0)
        p->count++;
    else if (cond < 0)
        p->left = addtree(p->left, w);
    else
        p->right = addtree(p->right, w);
    return p;
}

void treeprint(struct tnode *p) {
    if (p != NULL) {
        treeprint(p->left);
        printf("%4d %s\n", p->count, p->word);
        treeprint(p->right);
    }
}

int depth(struct tnode *p) {
    int l, r;
    if (p == NULL)
        return 0;
    l = depth(p->left);
    r = depth(p->right);
    return 1 + (l > r ? l : r);
}

void freetree(struct tnode *p) {
    if (p != NULL) {
        freetree(p->left);
        freetree(p->right);
        free(p->word);
        free(p);
    }
}

int getword(char *word, int lim) {
    int c;
    char *w = word;
    while ((c = getchar()) != EOF && !isalpha(c))
        ;
    if (c == EOF)
        return EOF;
    *w++ = tolower(c);
    while (--lim > 1 && (c = getchar()) != EOF && isalpha(c))
        *w++ = tolower(c);
    *w = '\0';
    return word[0];
}

int main() {
    struct tnode *root;
    char word[MAXWORD];

    root = NULL;
    while (getword(word, MAXWORD) != EOF)
        root = addtree(root, word);
    treeprint(root);
    printf("depth %d\n", depth(root));
    freetree(root);
    return 0;
}
