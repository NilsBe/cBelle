// A binary search tree: each node has a key, smaller keys go left, larger ones right. Inserting, searching, walking
// it in order (which sorts the keys), its height. The nodes come from a pool, as in list.c.
// expect-output: in order: 7 11 18 22 33 37 44 48 55 59 70 74 81 85 96
// expect-output: 15 keys, height 5
// expect-output: 48 is in the tree
// expect-output: 50 is not in the tree
#include "console.c"

struct tnode {
    int key;
    struct tnode *left;
    struct tnode *right;
};

struct tnode pool[64];
int used = 0;
struct tnode *root = 0;

struct tnode *insert(struct tnode *t, int key) {
    if (t == 0) {
        t = &pool[used];
        used++;
        t->key = key;
        t->left = 0;
        t->right = 0;
        return t;
    }
    if (key < t->key)
        t->left = insert(t->left, key);
    else if (key > t->key)
        t->right = insert(t->right, key);
    return t;
}

int contains(struct tnode *t, int key) {
    while (t != 0) {
        if (key == t->key)
            return 1;
        if (key < t->key)
            t = t->left;
        else
            t = t->right;
    }
    return 0;
}

void in_order(struct tnode *t) {
    if (t == 0)
        return;
    in_order(t->left);
    put_char(' ');
    print_int(t->key);
    in_order(t->right);
}

int height(struct tnode *t) {
    if (t == 0)
        return 0;
    int l = height(t->left), r = height(t->right);
    if (l > r)
        return l + 1;
    return r + 1;
}

void ask(int key) {
    print_int(key);
    if (contains(root, key) != 0)
        println(" is in the tree");
    else
        println(" is not in the tree");
}

int main() {
    int keys = 0;
    for (int k = 1; k <= 15; k++) {
        // the keys 0 .. 99 in a scattered order (37 and 100 have no common divisor)
        root = insert(root, k * 37 % 100);
        keys++;
    }
    print("in order:");
    in_order(root);
    println("");
    print_int(keys);
    print(" keys, height ");
    print_int(height(root));
    println("");
    ask(48);
    ask(50);
    return 0;
}
