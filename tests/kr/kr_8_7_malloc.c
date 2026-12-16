// K&R 8.7: a storage allocator of its own: a free list of blocks with a union header, morecore over sbrk
#include <stdio.h>
#include <unistd.h>
#include <string.h>

typedef long Align;   /* for alignment to long boundary */

union header {        /* block header */
    struct {
        union header *ptr;   /* next block if on free list */
        unsigned size;       /* size of this block, in units */
    } s;
    Align x;          /* force alignment of blocks */
};

typedef union header Header;

static Header base;            /* empty list to get started */
static Header *freep = NULL;   /* start of free list */
static int cores = 0;

#define NALLOC 1024   /* minimum units to request */

void myfree(void *ap);

/* morecore: ask the system for more memory */
static Header *morecore(unsigned nu) {
    char *cp;
    Header *up;

    if (nu < NALLOC)
        nu = NALLOC;
    cp = sbrk(nu * sizeof(Header));
    if (cp == (char *) -1)   /* no space at all */
        return NULL;
    up = (Header *) cp;
    up->s.size = nu;
    cores++;
    myfree((void *) (up + 1));
    return freep;
}

/* mymalloc: general-purpose storage allocator */
void *mymalloc(unsigned nbytes) {
    Header *p, *prevp;
    unsigned nunits;

    nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;
    if ((prevp = freep) == NULL) {   /* no free list yet */
        base.s.ptr = freep = prevp = &base;
        base.s.size = 0;
    }
    for (p = prevp->s.ptr; ; prevp = p, p = p->s.ptr) {
        if (p->s.size >= nunits) {   /* big enough */
            if (p->s.size == nunits)   /* exactly */
                prevp->s.ptr = p->s.ptr;
            else {   /* allocate tail end */
                p->s.size -= nunits;
                p += p->s.size;
                p->s.size = nunits;
            }
            freep = prevp;
            return (void *) (p + 1);
        }
        if (p == freep)   /* wrapped around free list */
            if ((p = morecore(nunits)) == NULL)
                return NULL;   /* none left */
    }
}

/* myfree: put block ap in free list */
void myfree(void *ap) {
    Header *bp, *p;

    bp = (Header *) ap - 1;   /* point to block header */
    for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr)
        if (p >= p->s.ptr && (bp > p || bp < p->s.ptr))
            break;   /* freed block at start or end of arena */
    if (bp + bp->s.size == p->s.ptr) {   /* join to upper nbr */
        bp->s.size += p->s.ptr->s.size;
        bp->s.ptr = p->s.ptr->s.ptr;
    } else
        bp->s.ptr = p->s.ptr;
    if (p + p->s.size == bp) {   /* join to lower nbr */
        p->s.size += bp->s.size;
        p->s.ptr = bp->s.ptr;
    } else
        p->s.ptr = bp;
    freep = p;
}

/* the units on the free list; prints the number of blocks */
unsigned freeunits(void) {
    Header *p = freep;
    unsigned total = 0;
    int blocks = 0;
    do {
        total += p->s.size;
        blocks++;
        p = p->s.ptr;
    } while (p != freep);
    printf("  free list: %d blocks\n", blocks);
    return total;
}

/* the units a request of n bytes takes, header included */
unsigned units(unsigned n) {
    return (n + sizeof(Header) - 1) / sizeof(Header) + 1;
}

int main() {
    char *a, *b, *c, *d;
    char *p[50];
    int i, ok;

    a = (char *) mymalloc(100);
    b = (char *) mymalloc(200);
    c = (char *) mymalloc(30);
    strcpy(a, "first block");
    strcpy(b, "second block");
    strcpy(c, "third");
    printf("%s, %s, %s\n", a, b, c);
    printf("aligned: %d\n", (int) (((unsigned long) a | (unsigned long) b | (unsigned long) c) % sizeof(Align)) == 0);
    printf("units free as expected: %d\n", freeunits() == NALLOC - units(100) - units(200) - units(30));
    myfree(b);
    printf("after free b: %d\n", freeunits() == NALLOC - units(100) - units(30));
    d = (char *) mymalloc(150);   /* fits into the hole of b */
    printf("d in b's place: %d\n", d >= b && d < b + 200);
    myfree(a);
    myfree(c);
    myfree(d);
    printf("all free: %d, one core: %d\n", freeunits() == NALLOC, cores == 1);

    /* many small blocks, then free all and check the contents survived */
    ok = 1;
    for (i = 0; i < 50; i++) {
        p[i] = (char *) mymalloc(40 + i);
        memset(p[i], 'a' + i % 26, 40 + i);
    }
    for (i = 0; i < 50; i++)
        if (p[i][39 + i] != 'a' + i % 26 || p[i][0] != 'a' + i % 26)
            ok = 0;
    for (i = 49; i >= 0; i -= 2)
        myfree(p[i]);
    for (i = 0; i < 50; i += 2)
        myfree(p[i]);
    printf("contents kept: %d, cores now %d\n", ok, cores);
    printf("all free again: %d\n", freeunits() == NALLOC);
    return 0;
}
