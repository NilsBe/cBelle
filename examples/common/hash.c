// Counting words with a hash table: each word of a text goes into one of 16 buckets by a hash of its letters; the
// words of a bucket form a list (each entry holds the number of the next one). A word seen before only counts up. At
// the end the words that came more than once, in the order they first came.
// expect-output: 30 words, 14 different ones; more than once:
// expect-output:   The 4
// expect-output:   quick 2
// expect-output:   fox 4
// expect-output:   lazy 2
// expect-output:   dog 4
// expect-output:   a 4
// expect-output:   is 2
// expect-output:   happy 2
#include "console.c"

enum { BUCKETS = 16, ROOM = 64 };

struct entry {
    const char *word;   // where the word starts in the text
    int length;
    int count;
    int next;           // the number of the next entry in the same bucket, -1 at the end
};

struct entry entries[64];
int used = 0;
int bucket[16];         // the number of the first entry of each bucket, -1: empty

// the same letters, ignoring capitals
int same_word(const char *a, const char *b, int n) {
    for (int i = 0; i < n; i++) {
        int x = a[i], y = b[i];
        if (x >= 'A' && x <= 'Z')
            x += 32;
        if (y >= 'A' && y <= 'Z')
            y += 32;
        if (x != y)
            return 0;
    }
    return 1;
}

int hash(const char *w, int n) {
    unsigned h = 5381;
    for (int i = 0; i < n; i++) {
        int c = w[i];
        if (c >= 'A' && c <= 'Z')
            c += 32;
        h = h * 33u + (unsigned)c;
    }
    return (int)(h % 16u);
}

void add(const char *w, int n) {
    int b = hash(w, n);
    for (int k = bucket[b]; k >= 0; k = entries[k].next) {
        struct entry *e = &entries[k];
        if (e->length == n && same_word(e->word, w, n) != 0) {
            e->count += 1;
            return;
        }
    }
    struct entry *e = &entries[used];
    e->word = w;
    e->length = n;
    e->count = 1;
    e->next = bucket[b];
    bucket[b] = used;
    used++;
}

int is_letter(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int main() {
    const char *text = "The quick brown fox jumps over the lazy dog. The dog sleeps, the fox runs: a quick fox is a "
                 "happy fox, and a lazy dog is a happy dog.";
    for (int b = 0; b < BUCKETS; b++)
        bucket[b] = -1;
    int i = 0, words = 0;
    while (text[i] != 0) {
        if (is_letter(text[i]) != 0) {
            int start = i;
            while (is_letter(text[i]) != 0)
                i++;
            add(text + start, i - start);
            words++;
        } else
            i++;
    }
    print_int(words);
    print(" words, ");
    print_int(used);
    println(" different ones; more than once:");
    for (int k = 0; k < used; k++) {
        struct entry *e = &entries[k];
        if (e->count > 1) {
            print("  ");
            for (int j = 0; j < e->length; j++)
                put_char(e->word[j]);
            print(" ");
            print_int(e->count);
            println("");
        }
    }
    return 0;
}
