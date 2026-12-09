/* A small emulator for the programs cbelle makes: it loads a PE file for x86 with 32 bits, runs the instructions
   the compiler writes and answers the calls of kernel32.dll itself. A test tool for systems without Windows.

       gcc -O2 -o x86emu x86emu.c
       x86emu program.exe [arguments]

   The exit code is the one of the program; 99 = the emulator stopped (an unknown instruction, a bad address).
   With EMU_STATS=1 it prints the number of instructions at the end. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define STACK_BASE 0x00100000u
#define STACK_SIZE 0x00100000u
#define ARGS_BASE  0x00300000u
#define ARGS_SIZE  0x00010000u
#define HEAP_BASE  0x10000000u
#define HEAP_SIZE  0x30000000u
#define API_BASE   0xF0000000u

enum { EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI };

static uint8_t *image, *stack, *args, *heap;
static uint32_t image_base, image_size, heap_used;
static uint32_t reg[8], eip;
static int zf, sf, cf, of;
static uint64_t steps;
static char *api_name[1024];
static int api_count;
static FILE *files[64];

static void die(const char *msg, uint32_t v) {
    fflush(stdout);
    fprintf(stderr, "x86emu: %s %08x (eip %08x, esp %08x, %llu instructions)\n", msg, v, eip, reg[ESP],
            (unsigned long long)steps);
    exit(99);
}

/* the n bytes at a lie in the area of size bytes at base (in 64 bits: a block larger than the area does not wrap) */
static int inside(uint32_t a, uint32_t n, uint32_t base, uint32_t size) {
    return a >= base && (uint64_t)(a - base) + n <= size;
}

static uint8_t *mem(uint32_t a, uint32_t n) {
    if (inside(a, n, image_base, image_size)) return image + (a - image_base);
    if (inside(a, n, STACK_BASE, STACK_SIZE)) return stack + (a - STACK_BASE);
    if (inside(a, n, HEAP_BASE, heap_used)) return heap + (a - HEAP_BASE);
    if (inside(a, n, ARGS_BASE, ARGS_SIZE)) return args + (a - ARGS_BASE);
    die("bad address", a);
    return 0;
}

static uint32_t rd32(uint32_t a) { uint32_t v; memcpy(&v, mem(a, 4), 4); return v; }
static void wr32(uint32_t a, uint32_t v) { memcpy(mem(a, 4), &v, 4); }
static uint8_t fetch8(void) { return *mem(eip++, 1); }
static uint32_t fetch32(void) { uint32_t v = rd32(eip); eip += 4; return v; }
static void push(uint32_t v) { reg[ESP] -= 4; wr32(reg[ESP], v); }
static uint32_t pop(void) { uint32_t v = rd32(reg[ESP]); reg[ESP] += 4; return v; }

/* a text of the program: the bytes up to its 0 */
static char *text(uint32_t a) {
    uint32_t n = 0;
    while (*mem(a + n, 1)) n++;
    return (char *)mem(a, n + 1);
}

/* ---- the operand of a ModRM byte ---- */

static int m_reg, m_rm, m_is_reg;
static uint32_t m_addr;

static void modrm(void) {
    uint8_t b = fetch8();
    int mod = b >> 6;
    m_reg = (b >> 3) & 7;
    m_rm = b & 7;
    m_is_reg = mod == 3;
    if (m_is_reg) return;
    uint32_t a;
    if (m_rm == 4) {
        uint8_t sib = fetch8();
        int index = (sib >> 3) & 7, base = sib & 7;
        a = (base == 5 && mod == 0) ? fetch32() : reg[base];
        if (index != 4) a += reg[index] << (sib >> 6);
    } else if (m_rm == 5 && mod == 0) a = fetch32();
    else a = reg[m_rm];
    if (mod == 1) a += (uint32_t)(int32_t)(int8_t)fetch8();
    else if (mod == 2) a += fetch32();
    m_addr = a;
}

static uint32_t get_rm32(void) { return m_is_reg ? reg[m_rm] : rd32(m_addr); }
static void set_rm32(uint32_t v) { if (m_is_reg) reg[m_rm] = v; else wr32(m_addr, v); }

static uint8_t get_rm8(void) {
    if (!m_is_reg) return *mem(m_addr, 1);
    if (m_rm >= 4) die("8-bit register", (uint32_t)m_rm);
    return (uint8_t)reg[m_rm];
}

static void set_rm8(uint8_t v) {
    if (!m_is_reg) { *mem(m_addr, 1) = v; return; }
    if (m_rm >= 4) die("8-bit register", (uint32_t)m_rm);
    reg[m_rm] = (reg[m_rm] & 0xFFFFFF00u) | v;
}

/* ---- arithmetic with the flags ---- */

static void logic_flags(uint32_t r) { zf = r == 0; sf = r >> 31; cf = 0; of = 0; }

/* op: 0 add, 1 or, 4 and, 5 sub, 6 xor, 7 cmp (the result of cmp is a) */
static uint32_t alu(int op, uint32_t a, uint32_t b) {
    uint32_t r;
    switch (op) {
    case 0: r = a + b; cf = r < a; of = (~(a ^ b) & (a ^ r)) >> 31; zf = r == 0; sf = r >> 31; return r;
    case 1: r = a | b; logic_flags(r); return r;
    case 4: r = a & b; logic_flags(r); return r;
    case 6: r = a ^ b; logic_flags(r); return r;
    case 5: case 7:
        r = a - b; cf = a < b; of = ((a ^ b) & (a ^ r)) >> 31; zf = r == 0; sf = r >> 31;
        return op == 5 ? r : a;
    }
    die("arithmetic", (uint32_t)op);
    return 0;
}

static int condition(int cc) {
    int r;
    switch (cc >> 1) {
    case 0: r = of; break;
    case 1: r = cf; break;
    case 2: r = zf; break;
    case 3: r = cf || zf; break;
    case 4: r = sf; break;
    case 6: r = sf != of; break;
    case 7: r = zf || sf != of; break;
    default: die("condition", (uint32_t)cc); r = 0;
    }
    return (cc & 1) ? !r : r;
}

/* ---- kernel32.dll ---- */

static uint32_t heap_alloc(uint32_t bytes) {
    uint32_t need = 8 + ((bytes + 7) & ~7u);
    if (bytes > HEAP_SIZE || heap_used + need > HEAP_SIZE) return 0;
    uint32_t a = HEAP_BASE + heap_used + 8;
    heap_used += need;
    wr32(a - 8, bytes);
    return a;
}

static void put_count(uint32_t a, size_t n) { if (a) wr32(a, (uint32_t)n); }

/* the function with number id: its arguments are at esp; it takes them off itself (stdcall) */
static void api(int id) {
    char *name = api_name[id];
    uint32_t a[7], r = 0;
    int n = 0;
    for (int i = 0; i < 7; i++) a[i] = 0;
#define ARGS(count) do { n = (count); for (int i = 0; i < n; i++) a[i] = rd32(reg[ESP] + 4 * (uint32_t)i); } while (0)
    if (!strcmp(name, "ExitProcess")) {
        ARGS(1);
        fflush(stdout);
        if (getenv("EMU_STATS")) fprintf(stderr, "x86emu: %llu instructions, heap %u bytes\n",
                                         (unsigned long long)steps, heap_used);
        exit((int)a[0]);
    } else if (!strcmp(name, "GetStdHandle")) { ARGS(1); r = 1; }
    else if (!strcmp(name, "GetProcessHeap")) { ARGS(0); r = 1; }
    else if (!strcmp(name, "GetCommandLineA")) { ARGS(0); r = ARGS_BASE; }
    else if (!strcmp(name, "HeapAlloc")) { ARGS(3); r = heap_alloc(a[2]); }
    else if (!strcmp(name, "HeapReAlloc")) {
        ARGS(4);
        uint32_t old = rd32(a[2] - 8);
        if (a[3] <= ((old + 7) & ~7u)) {
            /* it fits in place; bytes that come back are 0 again */
            if (a[3] < old) memset(mem(a[2] + a[3], old - a[3]), 0, old - a[3]);
            wr32(a[2] - 8, a[3]);
            r = a[2];
        } else {
            r = heap_alloc(a[3]);
            if (r) memcpy(mem(r, old), mem(a[2], old), old);
        }
    } else if (!strcmp(name, "CreateFileA")) {
        ARGS(7);
        FILE *f = fopen(text(a[0]), (a[1] & 0x80000000u) ? "rb" : "wb");
        r = 0xFFFFFFFFu;
        for (uint32_t h = 2; f && h < 64; h++) {
            if (!files[h]) { files[h] = f; r = h; break; }
        }
    } else if (!strcmp(name, "CloseHandle")) {
        ARGS(1);
        if (a[0] < 2 || a[0] >= 64 || !files[a[0]]) die("CloseHandle: handle", a[0]);
        r = fclose(files[a[0]]) == 0;
        files[a[0]] = 0;
    } else if (!strcmp(name, "WriteFile")) {
        ARGS(5);
        FILE *f = a[0] == 1 ? stdout : (a[0] < 64 ? files[a[0]] : 0);
        if (!f) die("WriteFile: handle", a[0]);
        size_t w = a[2] ? fwrite(mem(a[1], a[2]), 1, a[2], f) : 0;
        put_count(a[3], w);
        r = w == a[2];
    } else if (!strcmp(name, "ReadFile")) {
        ARGS(5);
        FILE *f = a[0] < 64 ? files[a[0]] : 0;
        if (!f) die("ReadFile: handle", a[0]);
        size_t got = a[2] ? fread(mem(a[1], a[2]), 1, a[2], f) : 0;
        put_count(a[3], got);
        r = !ferror(f);
    } else {
        fprintf(stderr, "x86emu: the function %s of kernel32.dll is not there\n", name);
        die("call", (uint32_t)id);
    }
    reg[EAX] = r;
    reg[ESP] += 4 * (uint32_t)n;
}

static void call(uint32_t target) {
    if (target >= API_BASE && target < API_BASE + (uint32_t)api_count) api((int)(target - API_BASE));
    else { push(eip); eip = target; }
}

/* ---- the instructions ---- */

static void run(void) {
    for (;;) {
        uint32_t at = eip, a, b;
        uint8_t op = fetch8();
        steps++;
        switch (op) {
        case 0x03: case 0x0B: case 0x23: case 0x2B: case 0x33: case 0x3B:   /* op r32, r/m32 */
            modrm();
            a = alu(op >> 3, reg[m_reg], get_rm32());
            reg[m_reg] = a;
            break;
        case 0x05: case 0x0D: case 0x25: case 0x2D: case 0x35: case 0x3D:   /* op eax, imm32 */
            reg[EAX] = alu(op >> 3, reg[EAX], fetch32());
            break;
        case 0x69: case 0x6B:                            /* imul r32, r/m32, imm32 / imm8 */
            modrm();
            a = get_rm32();
            b = op == 0x6B ? (uint32_t)(int32_t)(int8_t)fetch8() : fetch32();
            reg[m_reg] = (uint32_t)((int64_t)(int32_t)a * (int32_t)b);
            break;
        case 0x0F:
            op = fetch8();
            if (op >= 0x80 && op <= 0x8F) {             /* jcc rel32 */
                a = fetch32();
                if (condition(op & 15)) eip += a;
            } else if (op >= 0x90 && op <= 0x9F) {      /* setcc r/m8 */
                modrm();
                set_rm8((uint8_t)condition(op & 15));
            } else if (op == 0xAF) {                    /* imul r32, r/m32 */
                modrm();
                reg[m_reg] = (uint32_t)((int64_t)(int32_t)reg[m_reg] * (int32_t)get_rm32());
            } else if (op == 0xB6) {                    /* movzx r32, r/m8 */
                modrm();
                reg[m_reg] = get_rm8();
            } else { eip = at; die("unknown instruction 0F", op); }
            break;
        case 0x50: case 0x51: case 0x52: case 0x53: case 0x54: case 0x55: case 0x56: case 0x57:
            push(reg[op & 7]);
            break;
        case 0x58: case 0x59: case 0x5A: case 0x5B: case 0x5C: case 0x5D: case 0x5E: case 0x5F:
            a = pop();
            reg[op & 7] = a;
            break;
        case 0x6A: push((uint32_t)(int32_t)(int8_t)fetch8()); break;
        case 0x81: case 0x83:                           /* op r/m32, imm */
            modrm();
            b = op == 0x81 ? fetch32() : (uint32_t)(int32_t)(int8_t)fetch8();
            a = alu(m_reg, get_rm32(), b);
            if (m_reg != 7) set_rm32(a);
            break;
        case 0x85: modrm(); alu(4, get_rm32(), reg[m_reg]); break;          /* test */
        case 0x88: modrm(); if (m_reg >= 4) die("8-bit register", (uint32_t)m_reg); set_rm8((uint8_t)reg[m_reg]); break;
        case 0x89: modrm(); set_rm32(reg[m_reg]); break;
        case 0x8B: modrm(); reg[m_reg] = get_rm32(); break;
        case 0xA1: reg[EAX] = rd32(fetch32()); break;
        case 0xA3: wr32(fetch32(), reg[EAX]); break;
        case 0xB8: case 0xB9: case 0xBA: case 0xBB: case 0xBC: case 0xBD: case 0xBE: case 0xBF:
            reg[op & 7] = fetch32();
            break;
        case 0xC1: case 0xD3:                           /* shl, shr, sar r/m32 by imm8 or by cl */
            modrm();
            b = (op == 0xC1 ? fetch8() : reg[ECX]) & 31;
            a = get_rm32();
            if (m_reg == 4) a <<= b;
            else if (m_reg == 5) a >>= b;
            else if (m_reg == 7) a = (uint32_t)((int32_t)a >> b);
            else { eip = at; die("unknown shift", (uint32_t)m_reg); }
            set_rm32(a);
            if (b) { zf = a == 0; sf = a >> 31; }
            break;
        case 0xC3: eip = pop(); break;
        case 0xE8: a = fetch32(); call(eip + a); break;
        case 0xE9: a = fetch32(); eip += a; break;
        case 0xF7:
            modrm();
            a = get_rm32();
            if (m_reg == 2) set_rm32(~a);
            else if (m_reg == 3) { set_rm32(alu(5, 0, a)); cf = a != 0; }
            else if (m_reg == 6) {                      /* div */
                uint64_t n = ((uint64_t)reg[EDX] << 32) | reg[EAX];
                if (a == 0 || n / a > 0xFFFFFFFFu) { eip = at; die("division error", a); }
                reg[EAX] = (uint32_t)(n / a);
                reg[EDX] = (uint32_t)(n % a);
            } else if (m_reg == 7) {                    /* idiv */
                int64_t n = (int64_t)(((uint64_t)reg[EDX] << 32) | reg[EAX]);
                int64_t d = (int32_t)a;
                if (d == 0 || n / d > 0x7FFFFFFFLL || n / d < -0x80000000LL) { eip = at; die("division error", a); }
                reg[EAX] = (uint32_t)(n / d);
                reg[EDX] = (uint32_t)(n % d);
            } else { eip = at; die("unknown instruction F7", (uint32_t)m_reg); }
            break;
        case 0xFF:
            modrm();
            /* inc, dec r/m32 (x++ and x-- of cbelle; it reads no flags behind them) */
            if (m_reg == 0 || m_reg == 1) { set_rm32(get_rm32() + (m_reg == 0 ? 1u : 0xFFFFFFFFu)); break; }
            if (m_reg != 2) { eip = at; die("unknown instruction FF", (uint32_t)m_reg); }
            call(get_rm32());
            break;
        default:
            eip = at;
            die("unknown instruction", op);
        }
    }
}

/* ---- the PE file ---- */

static uint32_t le32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint32_t le16(const uint8_t *p) { return p[0] | ((uint32_t)p[1] << 8); }

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: x86emu program.exe [arguments]\n"); return 99; }
    FILE *f = fopen(argv[1], "rb");
    if (!f) { fprintf(stderr, "x86emu: %s not found\n", argv[1]); return 99; }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *file = malloc((size_t)size + 1);
    if (fread(file, 1, (size_t)size, f) != (size_t)size) { fprintf(stderr, "x86emu: cannot read\n"); return 99; }
    fclose(f);
    uint32_t pe = size > 0x40 ? le32(file + 0x3C) : 0;
    if (size < 0x200 || pe + 0xF8 > (uint32_t)size || memcmp(file + pe, "PE\0\0", 4) || le16(file + pe + 4) != 0x14C) {
        fprintf(stderr, "x86emu: %s is no PE file for x86\n", argv[1]);
        return 99;
    }
    uint32_t opt = pe + 24;
    image_base = le32(file + opt + 28);
    image_size = le32(file + opt + 56);
    image = calloc(image_size, 1);
    stack = calloc(STACK_SIZE, 1);
    args = calloc(ARGS_SIZE, 1);
    heap = calloc(HEAP_SIZE, 1);
    if (!image || !stack || !args || !heap) { fprintf(stderr, "x86emu: no memory\n"); return 99; }
    uint32_t sections = opt + le16(file + pe + 20);
    for (uint32_t i = 0; i < le16(file + pe + 6); i++) {
        const uint8_t *s = file + sections + 40 * i;
        uint32_t rva = le32(s + 12), raw = le32(s + 16), ptr = le32(s + 20);
        if (raw > le32(s + 8)) raw = le32(s + 8);
        if (rva + raw > image_size || ptr + raw > (uint32_t)size) { fprintf(stderr, "x86emu: bad section\n"); return 99; }
        memcpy(image + rva, file + ptr, raw);
    }
    /* the imports: each slot of an address table gets the number of its function */
    uint32_t imp = le32(file + opt + 104);
    for (; imp && le32(image + imp + 12); imp += 20) {
        if (strcasecmp((char *)image + le32(image + imp + 12), "kernel32.dll")) {
            fprintf(stderr, "x86emu: the DLL %s is not there\n", (char *)image + le32(image + imp + 12));
            return 99;
        }
        for (uint32_t slot = le32(image + imp + 16); le32(image + slot); slot += 4) {
            if (api_count == 1024) { fprintf(stderr, "x86emu: too many imports\n"); return 99; }
            api_name[api_count] = (char *)image + le32(image + slot) + 2;
            uint32_t v = API_BASE + (uint32_t)api_count++;
            memcpy(image + slot, &v, 4);
        }
    }
    /* the command line: the program and its arguments, each in quotes */
    size_t n = 0;
    for (int i = 1; i < argc; i++) {
        if (n + strlen(argv[i]) + 4 > ARGS_SIZE) { fprintf(stderr, "x86emu: command line too long\n"); return 99; }
        n += (size_t)sprintf((char *)args + n, i > 1 ? " \"%s\"" : "\"%s\"", argv[i]);
    }
    eip = image_base + le32(file + opt + 16);
    reg[ESP] = STACK_BASE + STACK_SIZE - 16;
    run();
    return 0;
}
