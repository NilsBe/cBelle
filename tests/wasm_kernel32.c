// The five functions of kernel32.dll that test.c calls, for --target wasm32-wasi: over WASI and the memory of the
// module, so that test.c runs unchanged in node (test.c includes this file under #ifdef __wasm__).
// The names of the parameters and locals here begin with k_, the globals with k32_: test.c has its own.

struct k32_iovec {
    char *base;
    int length;
};
int fd_write(int fd, struct k32_iovec *iovs, int count, char *written);
int wasm_memory_size();
int wasm_memory_grow(int pages);

struct k32_iovec k32_iov;
unsigned k32_place = 0;     // the next free byte of the heap (0: not begun)
unsigned k32_end = 0;       // the end of the memory

// -11: the output (fd 1)
unsigned GetStdHandle(int k_n) {
    return 1;
}

int WriteFile(unsigned k_h, const char *k_buf, unsigned k_n, char *k_written, unsigned k_ov) {
    k32_iov.base = (char *)k_buf;
    k32_iov.length = (int)k_n;
    return fd_write((int)k_h, &k32_iov, 1, k_written) == 0;
}

unsigned GetProcessHeap() {
    return 1;
}

// a block with its size in the 16 bytes in front of it, from the memory behind the last one; the memory that
// memory.grow gives is 0 (HEAP_ZERO_MEMORY), nothing is given back
char *HeapAlloc(unsigned k_heap, unsigned k_flags, unsigned k_bytes) {
    if (k32_place == 0) {
        k32_place = (unsigned)wasm_memory_size() * 65536;
        k32_end = k32_place;
    }
    unsigned k_size = (k_bytes + 16 + 15) / 16 * 16;
    while (k32_end < k32_place + k_size) {
        if (wasm_memory_grow(16) < 0) return 0;
        k32_end += 0x100000;
    }
    char *k_p = (char *)k32_place;
    k32_place += k_size;
    int *k_head = (int *)k_p;
    k_head[0] = (int)k_bytes;
    return k_p + 16;
}

char *HeapReAlloc(unsigned k_heap, unsigned k_flags, char *k_mem, unsigned k_bytes) {
    char *k_q = HeapAlloc(k_heap, k_flags, k_bytes);
    if (k_q == 0) return 0;
    int *k_head = (int *)(k_mem - 16);
    unsigned k_old = (unsigned)k_head[0];
    for (unsigned k_i = 0; k_i < k_old && k_i < k_bytes; k_i++) k_q[k_i] = k_mem[k_i];
    return k_q;
}
