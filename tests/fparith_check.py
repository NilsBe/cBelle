"""Checks fparith.c (double and float arithmetic for constant folding, with integers only) against gcc.

    python tests/fparith_check.py [count] [seed]      (from the folder cBelle, on Windows with WSL and its gcc)

Writes the operations (random bit patterns and edge cases: ties, carries into the exponent, subnormal results,
overflow, cancellation, huge and tiny quotients, conversions), translates fparith_test.c with bin/cbelle.exe
(windows-x86) and runs it, computes the same with doubles and floats of gcc in WSL (x64, SSE) and compares line by
line. Any NaN prints as "nan". Exit code 0 if every line matches. --keep DIR keeps the files (ops.txt, the exe).
"""
import os
import random
import struct
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
CBELLE = os.path.dirname(HERE)

REF_C = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
static double d_of(uint64_t u) { double d; memcpy(&d, &u, 8); return d; }
static float f_of(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
static void put_d(double d) {
    uint64_t u;
    if (d != d) { printf("nan\n"); return; }
    memcpy(&u, &d, 8);
    printf("%016llx\n", (unsigned long long)u);
}
static void put_f(float f) {
    uint32_t u;
    if (f != f) { printf("nan\n"); return; }
    memcpy(&u, &f, 4);
    printf("%08x\n", u);
}
static int cmp(double a, double b) { return a < b ? -1 : a > b ? 1 : a == b ? 0 : 2; }
int main(void) {
    char line[256], op[8];
    while (fgets(line, sizeof line, stdin)) {
        size_t n = strcspn(line, "\r\n");
        unsigned long long x = 0, y = 0;
        line[n] = 0;
        if (n == 0) continue;
        sscanf(line, "%7s %llx %llx", op, &x, &y);
        printf("%s = ", line);
        volatile double a = d_of(x), b = d_of(y);
        volatile float fa = f_of((uint32_t)x), fb = f_of((uint32_t)y);
        if (!strcmp(op, "add")) put_d(a + b);
        else if (!strcmp(op, "sub")) put_d(a - b);
        else if (!strcmp(op, "mul")) put_d(a * b);
        else if (!strcmp(op, "div")) put_d(a / b);
        else if (!strcmp(op, "cmp")) printf("%d\n", cmp(a, b));
        else if (!strcmp(op, "addf")) put_f(fa + fb);
        else if (!strcmp(op, "subf")) put_f(fa - fb);
        else if (!strcmp(op, "mulf")) put_f(fa * fb);
        else if (!strcmp(op, "divf")) put_f(fa / fb);
        else if (!strcmp(op, "cmpf")) printf("%d\n", cmp(fa, fb));
        else if (!strcmp(op, "i2d")) { volatile int32_t v = (int32_t)(uint32_t)x; put_d(v); }
        else if (!strcmp(op, "u2d")) { volatile uint32_t v = (uint32_t)x; put_d(v); }
        else if (!strcmp(op, "i2f")) { volatile int32_t v = (int32_t)(uint32_t)x; put_f(v); }
        else if (!strcmp(op, "u2f")) { volatile uint32_t v = (uint32_t)x; put_f(v); }
        else if (!strcmp(op, "l2d")) { volatile int64_t v = (int64_t)x; put_d(v); }
        else if (!strcmp(op, "ul2d")) { volatile uint64_t v = x; put_d(v); }
        else if (!strcmp(op, "l2f")) { volatile int64_t v = (int64_t)x; put_f(v); }
        else if (!strcmp(op, "ul2f")) { volatile uint64_t v = x; put_f(v); }
        else if (!strcmp(op, "d2f")) put_f((float)a);
        else if (!strcmp(op, "f2d")) put_d((double)fa);
        else if (!strcmp(op, "d2i")) printf("%08x\n", (uint32_t)(int32_t)a);
        else if (!strcmp(op, "d2u")) printf("%08x\n", (uint32_t)a);
        else if (!strcmp(op, "d2l")) printf("%016llx\n", (unsigned long long)(int64_t)a);
        else if (!strcmp(op, "d2ul")) printf("%016llx\n", (unsigned long long)(uint64_t)a);
        else if (!strcmp(op, "f2i")) printf("%08x\n", (uint32_t)(int32_t)fa);
        else if (!strcmp(op, "f2u")) printf("%08x\n", (uint32_t)fa);
        else if (!strcmp(op, "f2l")) printf("%016llx\n", (unsigned long long)(int64_t)fa);
        else if (!strcmp(op, "f2ul")) printf("%016llx\n", (unsigned long long)(uint64_t)fa);
        else printf("?\n");
    }
    return 0;
}
"""


def dbits(x):
    return struct.unpack("<Q", struct.pack("<d", x))[0]


def fbits(x):
    return struct.unpack("<I", struct.pack("<f", x))[0]


D_SPECIAL = [0, 1 << 63, 0x7FF0000000000000, 0xFFF0000000000000, 0x7FF8000000000000, 0x7FF0000000000001,
             0xFFF8000000000000, 1, 2, 3, 0x000FFFFFFFFFFFFF, 0x0010000000000000, 0x0010000000000001,
             0x001FFFFFFFFFFFFF, 0x7FEFFFFFFFFFFFFF, 0x7FEFFFFFFFFFFFFE, 0x3FF0000000000000, 0xBFF0000000000000,
             0x3FE0000000000000, 0x4000000000000000, 0x4008000000000000, 0x3FF0000000000001, 0x3FEFFFFFFFFFFFFF,
             0x4340000000000000, 0x4330000000000000, 0x3CA0000000000000, 0x3C90000000000000, 0x8000000000000001,
             0x800FFFFFFFFFFFFF]
F_SPECIAL = [0, 0x80000000, 0x7F800000, 0xFF800000, 0x7FC00000, 0x7F800001, 1, 2, 3, 0x007FFFFF, 0x00800000,
             0x00800001, 0x00FFFFFF, 0x7F7FFFFF, 0x7F7FFFFE, 0x3F800000, 0xBF800000, 0x3F000000, 0x40000000,
             0x3F800001, 0x3F7FFFFF, 0x4B800000, 0x33800000, 0x80000001]


def rand_double(rng):
    r = rng.random()
    if r < 0.25:
        return rng.getrandbits(64)
    if r < 0.35:
        return rng.choice(D_SPECIAL) ^ (rng.getrandbits(1) << 63)
    if r < 0.5:     # near 1, exponents close together
        return (rng.getrandbits(1) << 63) | ((1023 + rng.randint(-60, 60)) << 52) | rng.getrandbits(52)
    if r < 0.6:     # subnormal or near the smallest normal
        return (rng.getrandbits(1) << 63) | (rng.randint(0, 3) << 52) | rng.getrandbits(52)
    if r < 0.7:     # near the top
        return (rng.getrandbits(1) << 63) | (rng.randint(2040, 2046) << 52) | rng.getrandbits(52)
    if r < 0.85:    # few significant bits (exact products, ties)
        return (rng.getrandbits(1) << 63) | (rng.randint(1, 2046) << 52) | (rng.getrandbits(rng.randint(1, 27))
                                                                             << 25)
    return (rng.getrandbits(1) << 63) | (rng.randint(1, 2046) << 52) | rng.getrandbits(52)


def rand_float(rng):
    r = rng.random()
    if r < 0.25:
        return rng.getrandbits(32)
    if r < 0.35:
        return rng.choice(F_SPECIAL) ^ (rng.getrandbits(1) << 31)
    if r < 0.5:
        return (rng.getrandbits(1) << 31) | ((127 + rng.randint(-30, 30)) << 23) | rng.getrandbits(23)
    if r < 0.6:
        return (rng.getrandbits(1) << 31) | (rng.randint(0, 3) << 23) | rng.getrandbits(23)
    if r < 0.7:
        return (rng.getrandbits(1) << 31) | (rng.randint(248, 254) << 23) | rng.getrandbits(23)
    if r < 0.85:
        return (rng.getrandbits(1) << 31) | (rng.randint(1, 254) << 23) | (rng.getrandbits(rng.randint(1, 12)) << 11)
    return (rng.getrandbits(1) << 31) | (rng.randint(1, 254) << 23) | rng.getrandbits(23)


def partner_double(rng, a):
    """A second operand related to a: neighbours, half an ulp, the same exponent, far away."""
    r = rng.random()
    e = (a >> 52) & 0x7FF
    if r < 0.3:
        return rand_double(rng)
    if r < 0.45:
        return (a + rng.randint(-3, 3)) & 0xFFFFFFFFFFFFFFFF ^ (rng.getrandbits(1) << 63)
    if r < 0.6 and 54 <= e < 2047:      # half an ulp of a (a tie in a + b), or an odd multiple of a quarter ulp
        return (rng.getrandbits(1) << 63) | ((e - 53 - rng.randint(0, 1)) << 52) | (rng.getrandbits(3) << 49)
    if r < 0.75 and e < 2047:           # the same or a close exponent: cancellation
        ee = max(0, min(2046, e + rng.randint(-2, 2)))
        return (a & (1 << 63)) | (ee << 52) | rng.getrandbits(52)
    if r < 0.9:                         # far away (huge and tiny quotients, the bit for the rest in a + b)
        ee = max(0, min(2046, (e + rng.choice([-1, 1]) * rng.randint(55, 2046)) % 2047))
        return (rng.getrandbits(1) << 63) | (ee << 52) | rng.getrandbits(52)
    return (rng.getrandbits(1) << 63) | ((2046 - e if 0 < e < 2047 else 1023) << 52) | rng.getrandbits(52)


def partner_float(rng, a):
    r = rng.random()
    e = (a >> 23) & 0xFF
    if r < 0.3:
        return rand_float(rng)
    if r < 0.45:
        return (a + rng.randint(-3, 3)) & 0xFFFFFFFF ^ (rng.getrandbits(1) << 31)
    if r < 0.6 and 25 <= e < 255:
        return (rng.getrandbits(1) << 31) | ((e - 24 - rng.randint(0, 1)) << 23) | (rng.getrandbits(3) << 20)
    if r < 0.75 and e < 255:
        ee = max(0, min(254, e + rng.randint(-2, 2)))
        return (a & (1 << 31)) | (ee << 23) | rng.getrandbits(23)
    if r < 0.9:
        ee = max(0, min(254, (e + rng.choice([-1, 1]) * rng.randint(25, 254)) % 255))
        return (rng.getrandbits(1) << 31) | (ee << 23) | rng.getrandbits(23)
    return (rng.getrandbits(1) << 31) | ((254 - e if 0 < e < 255 else 127) << 23) | rng.getrandbits(23)


def rand_int64(rng):
    r = rng.random()
    if r < 0.3:
        return rng.getrandbits(64)
    if r < 0.6:
        return rng.getrandbits(rng.randint(1, 64))
    # around the rounding of a float and a double: a run of bits, then a tail
    top = rng.randint(25, 63)
    v = (1 << top) | (rng.getrandbits(top - 23) << 23 if top > 23 else 0)
    v |= rng.choice([0, 1, 1 << (top - 24), (1 << (top - 24)) + 1, (1 << (top - 24)) - 1, 1 << (top - 53)
                     if top >= 53 else 1, rng.getrandbits(max(1, top - 24))])
    return (v ^ (rng.getrandbits(1) << 63)) & 0xFFFFFFFFFFFFFFFF


def in_range(rng, lo, hi):
    """A double in (lo, hi) as a value, of many sizes, with a fraction."""
    r = rng.random()
    if r < 0.5:
        v = rng.uniform(lo, hi)
    else:
        v = rng.choice([-1, 1]) * 2.0 ** rng.uniform(-30, 64) * rng.random()
    if not (lo < v < hi):
        v = 0.5
    return v


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    keep = None
    if "--keep" in sys.argv:
        keep = sys.argv[sys.argv.index("--keep") + 1]
        args = [a for a in args if a != keep]
    count = int(args[0]) if args else 30000
    rng = random.Random(int(args[1]) if len(args) > 1 else 1)
    ops = []
    for a in D_SPECIAL:
        for b in D_SPECIAL:
            for op in ("add", "sub", "mul", "div", "cmp"):
                ops.append("%s %016x %016x" % (op, a, b))
    for a in F_SPECIAL:
        for b in F_SPECIAL:
            for op in ("addf", "subf", "mulf", "divf", "cmpf"):
                ops.append("%s %08x %08x" % (op, a, b))
    ints = [0, 1, 0xFFFFFFFF, 0x80000000, 0x7FFFFFFF, 0x01000001, 0x01000003, 0x00FFFFFF, 0x7FFFFFC0, 0xFFFFFF7F]
    for x in ints:
        for op in ("i2d", "u2d", "i2f", "u2f"):
            ops.append("%s %08x" % (op, x))
    longs = [0, 1, 0x8000008000000001, 0x8000008000000000, 0x8000000000000000, 0xFFFFFFFFFFFFFFFF,
             0x7FFFFFFFFFFFFFFF, 0x0020000000000001, 0x0020000000000003, 0x7FFFFFFFFFFFFE00, 0xFFFFFC0000000001]
    for x in longs:
        for op in ("l2d", "ul2d", "l2f", "ul2f"):
            ops.append("%s %016x" % (op, x))
    for x in D_SPECIAL:
        ops.append("d2f %016x" % x)
    for x in F_SPECIAL:
        ops.append("f2d %08x" % x)
    edges_d = [0.0, -0.0, 0.999, -0.999, 2147483647.9, -2147483648.9, 4294967295.9, 2.0 ** 63 - 1024,
               -2.0 ** 63, 2.0 ** 64 - 2048, 2.0 ** 63, 1e-300, -1e-300]
    for v in edges_d:
        if -2.0 ** 31 - 1 < v < 2.0 ** 31:
            ops.append("d2i %016x" % dbits(v))
        if -1 < v < 2.0 ** 32:
            ops.append("d2u %016x" % dbits(v))
        if -2.0 ** 63 - 1 < v < 2.0 ** 63:
            ops.append("d2l %016x" % dbits(v))
        if -1 < v < 2.0 ** 64:
            ops.append("d2ul %016x" % dbits(v))
    # random
    names_d = ("add", "sub", "mul", "div", "cmp")
    names_f = ("addf", "subf", "mulf", "divf", "cmpf")
    while len(ops) < count:
        r = rng.random()
        if r < 0.45:
            a = rand_double(rng)
            ops.append("%s %016x %016x" % (rng.choice(names_d), a, partner_double(rng, a)))
        elif r < 0.75:
            a = rand_float(rng)
            ops.append("%s %08x %08x" % (rng.choice(names_f), a, partner_float(rng, a)))
        elif r < 0.82:
            x = rand_int64(rng)
            ops.append("%s %016x" % (rng.choice(("l2d", "ul2d", "l2f", "ul2f")), x))
            ops.append("%s %08x" % (rng.choice(("i2d", "u2d", "i2f", "u2f")), rand_int64(rng) & 0xFFFFFFFF))
        elif r < 0.9:
            ops.append("d2f %016x" % rand_double(rng))
            ops.append("f2d %08x" % rand_float(rng))
        else:
            k = rng.choice(("i", "u", "l", "ul"))
            lo, hi = {"i": (-2.0 ** 31 - 1, 2.0 ** 31), "u": (-1.0, 2.0 ** 32), "l": (-2.0 ** 63 - 1, 2.0 ** 63),
                      "ul": (-1.0, 2.0 ** 64)}[k]
            v = in_range(rng, lo, hi)
            ops.append("d2%s %016x" % (k, dbits(v)))
            f = struct.unpack("<f", struct.pack("<f", v))[0]
            if lo < f < hi:
                ops.append("f2%s %08x" % (k, fbits(f)))
    tmp = keep or tempfile.mkdtemp(prefix="fparith_")
    os.makedirs(tmp, exist_ok=True)
    opsf = os.path.join(tmp, "ops.txt")
    with open(opsf, "w", newline="\n") as f:
        f.write("\n".join(ops) + "\n")
    exe = os.path.join(tmp, "fparith_test.exe")
    subprocess.check_call([os.path.join(CBELLE, "bin", "cbelle.exe"), os.path.join(HERE, "fparith_test.c"), exe,
                           "-I", os.path.join(CBELLE, "lib")])
    with open(os.path.join(tmp, "ref.c"), "w") as f:
        f.write(REF_C)
    env = dict(os.environ, MSYS_NO_PATHCONV="1")
    w = "/mnt/" + tmp[0].lower() + tmp[2:].replace("\\", "/")
    subprocess.check_call(["wsl", "bash", "-c", "gcc -O2 -o '%s/ref' '%s/ref.c'" % (w, w)], env=env)
    with open(opsf, "rb") as f:
        t = time.time()
        mine = subprocess.run([exe], stdin=f, stdout=subprocess.PIPE, check=True).stdout
        took = time.time() - t
    # the redirection inside WSL: a pipe from Windows into wsl.exe can hang
    ref = subprocess.run(["wsl", "bash", "-c", "'%s/ref' < '%s/ops.txt'" % (w, w)], stdout=subprocess.PIPE, env=env,
                         check=True).stdout
    mine = mine.decode().replace("\r\n", "\n").splitlines()
    ref = ref.decode().replace("\r\n", "\n").splitlines()
    bad = 0
    if len(mine) != len(ref):
        print("line counts differ: %d (cbelle) vs %d (gcc)" % (len(mine), len(ref)))
        bad += 1
    for a, b in zip(mine, ref):
        if a != b:
            bad += 1
            if bad <= 25:
                print("cbelle: %s\ngcc:    %s" % (a, b))
    print("%d operations, %d differ; the cbelle build took %.2f s for all" % (len(ref), bad, took))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
