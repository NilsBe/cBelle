// malloc, calloc, realloc and free on macOS, for cBelle: the malloc of the libSystem gives addresses above 4 GB, which
// a pointer of cBelle (32 bits) does not reach. These take their blocks from a heap of the program instead: from
// 256 MB on (on Apple Silicon that is the segment __HEAP of the program, up to 1.5 GB; on Intel up to 1.75 GB), mapped
// with mmap in steps of 1 MB. A block has 16 bytes in front of it (its class) and the size of its class: a power of 2,
// 16 bytes and up. A freed block goes onto the list of its class, and the next malloc of that class takes it again.
// A program takes them with #include "malloc.c" and -I cBelle\lib\macos -I cBelle\lib; the same line gives the malloc
// of the C library on Linux (lib\linux\malloc.c) and on Windows (lib\windows\malloc.c).
// The names of the parameters and locals here begin with m_: in cBelle a local may not have the name of a global of
// the program that includes this file.
char *mmap(char *address, unsigned length, int protection, int flags, int fd, int offset);

#ifdef __arm64__
unsigned mem_end = 0x60000000;      // the end of __HEAP
#else
unsigned mem_end = 0x70000000;
#endif
unsigned mem_place = 0x10000000;    // the first byte of the heap not handed out yet
unsigned mem_mapped = 0x10000000;   // the end of what mmap gave so far
int mem_free[32];                   // the first free block of each class (its place, 0: none)

// the heap up to m_end at least: more of it from mmap (MAP_FIXED | MAP_PRIVATE | MAP_ANON); 0 if it does not fit
int mem_grow(unsigned m_end) {
    if (m_end > mem_end) return 0;
    while (mem_mapped < m_end) {
        char *m_q = mmap((char *)mem_mapped, 0x100000, 3, 0x1012, -1, 0);
        if ((int)m_q == -1) return 0;
        mem_mapped += 0x100000;
    }
    return 1;
}

// the class for m_n bytes: the smallest k with 16 << k >= m_n
int mem_class(unsigned m_n) {
    int m_k = 0;
    while ((16U << m_k) < m_n)
        m_k++;
    return m_k;
}

void *malloc(unsigned m_n) {
    if (m_n > 0x20000000) return 0;
    int m_k = mem_class(m_n);
    unsigned m_b = (unsigned)mem_free[m_k];
    if (m_b != 0) {
        int *m_h = (int *)m_b;
        mem_free[m_k] = m_h[1];
        return (char *)(m_b + 16);
    }
    unsigned m_size = (16U << m_k) + 16;
    if (!mem_grow(mem_place + m_size)) return 0;
    m_b = mem_place;
    mem_place += m_size;
    int *m_h = (int *)m_b;
    m_h[0] = m_k;
    return (char *)(m_b + 16);
}

void free(void *m_p) {
    if (m_p == 0) return;
    int *m_h = (int *)((char *)m_p - 16);
    int m_k = m_h[0];
    m_h[1] = mem_free[m_k];
    mem_free[m_k] = (int)((char *)m_p - 16);
}

// the bytes of a new block are 0 (a block taken again from its list holds what was in it)
void *calloc(unsigned m_count, unsigned m_size) {
    if (m_size != 0 && m_count > 0x20000000 / m_size) return 0;
    unsigned m_n = m_count * m_size;
    char *m_p = malloc(m_n);
    if (m_p == 0) return 0;
    for (int m_i = 0; m_i < (int)m_n; m_i++)
        m_p[m_i] = 0;
    return m_p;
}

// a block that has room for m_n bytes stays where it is; else a new one with the bytes of the old one
void *realloc(void *m_p, unsigned m_n) {
    if (m_p == 0) return malloc(m_n);
    int *m_h = (int *)((char *)m_p - 16);
    unsigned m_room = 16U << m_h[0];
    if (m_n <= m_room) return m_p;
    char *m_q = malloc(m_n);
    if (m_q == 0) return 0;
    for (int m_i = 0; m_i < (int)m_room; m_i++)
        m_q[m_i] = ((char *)m_p)[m_i];
    free(m_p);
    return m_q;
}
