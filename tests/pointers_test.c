// cBelle: pointers to pointers and arrays of pointers (plan_sprache.md B1) on every target, with the console functions
// all have (as goto_test.c). Each line is a check; gcc -m32 -funsigned-char -fwrapv prints the same lines
// (pointers_test.out).
#include "console.c"

struct node {
    int value;
    struct node *next;
};

struct table {
    int count;
    char *names[4];
};

typedef char *PSTR;

int counts[3];
int *slots[3];
char **global_list = 0;
struct node *heads[2];
// strings as values at the top level (main puts their addresses in at its start)
char *greeting = "hello";
char *days[] = {"mon", "tue", "wed"};
char *sparse[5] = {"first", 0, "third"};
PSTR named = "typedef";

void show(char *tag, int a) {
    print(tag);
    print(" ");
    print_int(a);
    println("");
}

void show_text(char *tag, char *text) {
    print(tag);
    print(" ");
    println(text);
}

int length(char *s) {
    int n = 0;
    while (s[n])
        n++;
    return n;
}

int compare(char *a, char *b) {
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a - *b;
}

// the words in alphabetical order: the pointers move, the strings stay
void sort(char **words, int n) {
    for (int i = 1; i < n; i++) {
        char *w = words[i];
        int j = i - 1;
        while (j >= 0 && compare(words[j], w) > 0) {
            words[j + 1] = words[j];
            j--;
        }
        words[j + 1] = w;
    }
}

// the arguments as main gets them: the count, then each one
void echo(int argc, char **argv) {
    show("argc", argc);
    while (--argc > 0)
        show_text("arg", *++argv);
}

// set *out to the longest of the words
void longest(char **words, int n, char **out) {
    *out = words[0];
    for (int i = 1; i < n; i++) {
        if (length(words[i]) > length(*out))
            *out = words[i];
    }
}

void swap(int **a, int **b) {
    int *t = *a;
    *a = *b;
    *b = t;
}

// insert at the front of a list through a pointer to its head
void push(struct node **head, struct node *n, int value) {
    n->value = value;
    n->next = *head;
    *head = n;
}

// remove the first node with value through a pointer to the link that points to it
void remove_value(struct node **link, int value) {
    while (*link) {
        if ((*link)->value == value) {
            *link = (*link)->next;
            return;
        }
        link = &(*link)->next;
    }
}

int sum_list(struct node *p) {
    int sum = 0;
    while (p) {
        sum = sum * 10 + p->value;
        p = p->next;
    }
    return sum;
}

char **pick(char **words, int i) {
    return words + i;
}

int main() {
    // an array of pointers with values, sorted
    char *words[] = {"pear", "apple", "fig", "banana"};
    sort(words, 4);
    for (int i = 0; i < 4; i++)
        show_text("sorted", words[i]);
    show("sizeof words", sizeof(words));
    show("sizeof words[0]", sizeof(words[0]));
    show("sizeof char **", sizeof(char **));

    // as argv
    char *arg_list[4];
    arg_list[0] = "prog";
    arg_list[1] = "one";
    arg_list[2] = "two";
    arg_list[3] = 0;
    echo(3, arg_list);

    // char ** through a parameter, *out = ...
    char *best = 0;
    longest(words, 4, &best);
    show_text("longest", best);

    // p[i][j], *p[i], **p, pointer arithmetic on char **
    char **p = words;
    show("p[1][0]", p[1][0]);
    show("**p", **p);
    show("*p[2]", *p[2]);
    p++;
    show_text("p++", *p);
    p += 2;
    show_text("p += 2", *p);
    show("p - words", p - words);
    show("p > words", p > words);
    show_text("pick", *pick(words, 2));
    show("pick == words + 2", pick(words, 2) == words + 2);

    // char ***
    char ***pp = &p;
    show_text("**pp", **pp);
    show("pp[0][0][1]", pp[0][0][1]);

    // int **
    int a = 1, b = 2;
    int *x = &a, *y = &b;
    swap(&x, &y);
    show("*x", *x);
    show("*y", *y);
    int **px = &x;
    **px = 7;
    show("b", b);

    // global arrays of pointers
    for (int i = 0; i < 3; i++) {
        counts[i] = i * 3;
        slots[i] = &counts[i];
    }
    show("*slots[2]", *slots[2]);
    *slots[1] += 10;
    show("counts[1]", counts[1]);
    global_list = words;
    show_text("global_list[3]", global_list[3]);

    // strings as values of pointers at the top level
    show_text("greeting", greeting);
    for (int i = 0; i < 3; i++)
        show_text("days", days[i]);
    show("sizeof days", sizeof(days));
    show("sparse[1] == 0", sparse[1] == 0);
    show("sparse[4] == 0", sparse[4] == 0);
    show_text("sparse[2]", sparse[2]);
    show_text("named", named);
    days[1] = "thu";
    show_text("days[1]", days[1]);
    sort(days, 3);
    show_text("sorted days[0]", days[0]);

    // an array of pointers in a struct
    struct table t;
    t.count = 2;
    t.names[0] = "left";
    t.names[1] = "right";
    struct table *tp = &t;
    show_text("tp->names[1]", tp->names[1]);
    show("tp->names[0][3]", tp->names[0][3]);
    char **np = tp->names;
    show_text("np[0]", np[0]);

    // a typedef of a pointer and one star more
    PSTR names[2];
    names[0] = "typedef";
    PSTR *q = names;
    show_text("*q", *q);

    // struct node **
    struct node n1, n2, n3;
    struct node *head = 0;
    push(&head, &n1, 1);
    push(&head, &n2, 2);
    push(&head, &n3, 3);
    show("list", sum_list(head));
    remove_value(&head, 2);
    show("removed 2", sum_list(head));
    remove_value(&head, 3);
    show("removed 3", sum_list(head));
    heads[0] = head;
    heads[1] = &n2;
    show("heads[0]->value", heads[0]->value);
    struct node **hp = heads;
    hp++;
    show("(*hp)->value", (*hp)->value);
    return 0;
}
