// A linked list: each node holds a value and a pointer to the next one. The nodes come from a pool (an array of
// structs at the top level), so the program needs no malloc and runs on the boards too. Numbers are inserted in
// order, one is removed, the list is reversed by turning the pointers around.
// expect-output: sorted:   3 7 19 19 42 88  (6 nodes)
// expect-output: removed:  3 7 19 42 88  (5 nodes)
// expect-output: reverse:  88 42 19 7 3  (5 nodes)
#include "console.c"

struct node {
    int value;
    struct node *next;
};

struct node pool[32];
int used = 0;
struct node *head = 0;

struct node *new_node(int value) {
    struct node *n = &pool[used];
    used++;
    n->value = value;
    n->next = 0;
    return n;
}

// value at its place in the ascending list
void insert(int value) {
    struct node *n = new_node(value);
    if (head == 0 || head->value >= value) {
        n->next = head;
        head = n;
        return;
    }
    struct node *p = head;
    while (p->next != 0 && p->next->value < value)
        p = p->next;
    n->next = p->next;
    p->next = n;
}

// the first node with value out of the list; 1 when there was one
int remove_value(int value) {
    if (head == 0)
        return 0;
    if (head->value == value) {
        head = head->next;
        return 1;
    }
    struct node *p = head;
    while (p->next != 0) {
        if (p->next->value == value) {
            p->next = p->next->next;
            return 1;
        }
        p = p->next;
    }
    return 0;
}

void reverse() {
    struct node *done = 0;
    while (head != 0) {
        struct node *rest = head->next;
        head->next = done;
        done = head;
        head = rest;
    }
    head = done;
}

void show(const char *label) {
    print(label);
    int n = 0;
    for (struct node *p = head; p != 0; p = p->next) {
        put_char(' ');
        print_int(p->value);
        n++;
    }
    print("  (");
    print_int(n);
    println(" nodes)");
}

int main() {
    insert(42);
    insert(7);
    insert(19);
    insert(3);
    insert(88);
    insert(19);
    show("sorted:  ");
    remove_value(19);
    remove_value(100);
    show("removed: ");
    reverse();
    show("reverse: ");
    return 0;
}
