// K&R 6.7: typedef, names for types (Length, String, Treeptr, Treenode) and a pointer to function PFI
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef int Length;
typedef char *String;

typedef struct tnode *Treeptr;

typedef struct tnode {
    char *word;
    int count;
    Treeptr left;
    Treeptr right;
} Treenode;

typedef int (*PFI)(char *, char *);

Treeptr talloc(void) {
    return (Treeptr)malloc(sizeof(Treenode));
}

Treeptr add(Treeptr p, String w) {
    if (p == NULL) {
        p = talloc();
        p->word = w;
        p->count = 1;
        p->left = p->right = NULL;
    } else if (strcmp(w, p->word) == 0)
        p->count++;
    else if (strcmp(w, p->word) < 0)
        p->left = add(p->left, w);
    else
        p->right = add(p->right, w);
    return p;
}

void walk(Treeptr p) {
    if (p) {
        walk(p->left);
        printf("%s:%d ", p->word, p->count);
        walk(p->right);
    }
}

int lencmp(char *a, char *b) {
    return (int)strlen(a) - (int)strlen(b);
}

int main() {
    Length len, maxlen = 0;
    Length *lengths[3];
    String p, lineptr[6] = { "delta", "alpha", "charlie", "bravo", "alpha", "echo" };
    PFI strfn = (PFI)strcmp;
    PFI fns[2];
    Treeptr root = NULL;
    int i;

    for (i = 0; i < 6; i++) {
        len = strlen(lineptr[i]);
        if (len > maxlen)
            maxlen = len;
    }
    printf("maxlen %d\n", maxlen);
    lengths[0] = &len;
    lengths[1] = &maxlen;
    printf("%d %d\n", *lengths[0], *lengths[1]);
    p = (String)malloc(16);
    strcpy(p, "typedef");
    printf("%s\n", p);
    for (i = 0; i < 6; i++)
        root = add(root, lineptr[i]);
    walk(root);
    printf("\n");
    fns[0] = strfn;
    fns[1] = lencmp;
    printf("%d %d\n", fns[0]("abc", "abd") < 0, fns[1]("charlie", "echo"));
    printf("%d\n", (*strfn)("same", "same"));
    printf("%d\n", (int)(sizeof(Length) == sizeof(int)));
    return 0;
}
