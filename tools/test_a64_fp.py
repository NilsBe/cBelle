"""The floating point instructions of a64_emu.py against real A64: every instruction word below runs on many operands in
an aarch64 Linux program (aarch64-linux-gnu-gcc, run by qemu-aarch64 in WSL) and in the emulator; the results (all 128
bits of v0, x0, NZCV and for loads and stores x1 and the memory) must be the same bit for bit. Then the
emulator's printf of doubles (%f %e %g %a with flags, width, precision) and strtod against glibc (gcc in WSL), and ldr
literal.

    python test_a64_fp.py [--cases N] [--seed S] [--keep DIR]

N operand sets per instruction word (default 600). Needs WSL with aarch64-linux-gnu-gcc and qemu-aarch64.
"""
import os
import random
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import a64_emu as emu                                   # noqa: E402

M64 = (1 << 64) - 1
NREC = 24                                               # 64-bit words of an input and of an output record

# The record of a case (in[24]): in[0..2] the bits of v1, v2, v3 (loaded with ldr d: the upper bits zero), in[3] x1,
# in[4] NZCV, in[5] x2, in[8..23] a buffer of 128 bytes; for a load or store x1 points into its middle (in + 128).
# Out: out[0..1] v0 (128 bits), out[2] x0, out[3] NZCV, out[4] x1 (as an offset from in + 128 for memory), out[8..23]
# the buffer. Before the instruction v0 and x0 are all ones (so a write that should clear bits shows it).


def enc_fp(typ, base, rd=0, rn=1, rm=2, ra=3):
    return base | (typ << 22) | (rm << 16) | (ra << 10) | (rn << 5) | rd


def words():
    """(name, word, operand kind, type: 0 single, 1 double) of every instruction tested"""
    out = []
    for typ, t in ((0, "s"), (1, "d")):
        for o, name in enumerate(("fmul", "fdiv", "fadd", "fsub", "fmax", "fmin", "fmaxnm", "fminnm", "fnmul")):
            out.append(("%s %s" % (name, t), enc_fp(typ, 0x1E200800 | (o << 12), ra=0), "fp2", typ))
        for o, name in ((0, "fmov"), (1, "fabs"), (2, "fneg"), (3, "fsqrt"), (8, "frintn"), (9, "frintp"),
                        (10, "frintm"), (11, "frintz"), (12, "frinta"), (14, "frintx"), (15, "frinti")):
            out.append(("%s %s" % (name, t), enc_fp(typ, 0x1E204000 | (o << 15), rm=0, ra=0), "fp1", typ))
        out.append(("fcvt %s" % ("d<-s" if typ == 0 else "s<-d"), enc_fp(typ, 0x1E204000 | ((5 - typ) << 15), rm=0,
                                                                         ra=0), "fp1", typ))
        for o1 in (0, 1):
            for o0 in (0, 1):
                name = ("fmadd", "fmsub", "fnmadd", "fnmsub")[2 * o1 + o0]
                out.append(("%s %s" % (name, t), enc_fp(typ, 0x1F000000 | (o1 << 21) | (o0 << 15)), "fp3", typ))
        out.append(("fcmp %s" % t, enc_fp(typ, 0x1E202000, rd=0, ra=0), "fp2", typ))
        out.append(("fcmpe %s" % t, enc_fp(typ, 0x1E202010, rd=0, ra=0), "fp2", typ))
        out.append(("fcmp %s, #0" % t, enc_fp(typ, 0x1E202008, rd=0, rm=0, ra=0), "fp2", typ))
        out.append(("fcmpe %s, #0" % t, enc_fp(typ, 0x1E202018, rd=0, rm=0, ra=0), "fp2", typ))
        for cond in (0, 1, 10, 11, 12, 14):
            out.append(("fccmp %s cond %d" % (t, cond), enc_fp(typ, 0x1E200400 | (cond << 12) | 0b0101, rd=0, ra=0),
                        "fp2", typ))
            out.append(("fccmpe %s cond %d" % (t, cond), enc_fp(typ, 0x1E200410 | (cond << 12) | 0b1010, rd=0, ra=0),
                        "fp2", typ))
            out.append(("fcsel %s cond %d" % (t, cond), enc_fp(typ, 0x1E200C00 | (cond << 12), ra=0), "fp2", typ))
        for imm8 in (0x00, 0x70, 0xF0, 0x7F, 0xFF, 0x80, 0x3F, 0x40, 0x0F, 0x55, 0xAA, 0xC5):
            out.append(("fmov %s #%02x" % (t, imm8), 0x1E201000 | (typ << 22) | (imm8 << 13), "none", typ))
        for sf in (0, 1):
            r = "x" if sf else "w"
            for name, rmode, op in (("fcvtns", 0, 0), ("fcvtnu", 0, 1), ("fcvtas", 0, 4), ("fcvtau", 0, 5),
                                    ("fcvtps", 1, 0), ("fcvtpu", 1, 1), ("fcvtms", 2, 0), ("fcvtmu", 2, 1),
                                    ("fcvtzs", 3, 0), ("fcvtzu", 3, 1)):
                out.append(("%s %s<-%s" % (name, r, t), (sf << 31) | 0x1E200000 | (typ << 22) | (rmode << 19)
                            | (op << 16) | (1 << 5), "fp1", typ))
            for name, op in (("scvtf", 2), ("ucvtf", 3)):
                out.append(("%s %s<-%s" % (name, t, r), (sf << 31) | 0x1E200000 | (typ << 22) | (op << 16) | (1 << 5),
                            "int", typ))
            if sf == typ:
                out.append(("fmov %s<-%s" % (r, t), (sf << 31) | 0x1E260000 | (typ << 22) | (1 << 5), "fp1", typ))
                out.append(("fmov %s<-%s" % (t, r), (sf << 31) | 0x1E270000 | (typ << 22) | (1 << 5), "int", typ))
    # loads and stores: v0 (and v1 for the pairs) with base x1 = in + 128, x2 an index register
    for lg, t in ((0, "b"), (1, "h"), (2, "s"), (3, "d"), (4, "q")):
        size = (lg & 3) << 30
        hi = 0x800000 if lg == 4 else 0                 # opc<1> of q
        scale = 1 << lg
        for load in (0, 1):
            nm = ("str", "ldr")[load]
            L = load << 22
            out.append(("%s %s [x1,#%d]" % (nm, t, 3 * scale), size | 0x3D000000 | hi | L | (3 << 10) | (1 << 5),
                        "mem", 0))
            for imm, mode, mn in ((-7, 0, "ldur"), (5, 0, "ldur"), (-16, 1, "post"), (16, 1, "post"),
                                  (-32, 3, "pre"), (8, 3, "pre")):
                out.append(("%s %s %s %d" % (nm, t, mn, imm), size | 0x3C000000 | hi | L | ((imm & 0x1FF) << 12)
                            | (mode << 10) | (1 << 5), "mem", 0))
            for opt, S, on in ((3, 0, "lsl0"), (3, 1, "lsl"), (6, 1, "sxtw"), (2, 0, "uxtw")):
                out.append(("%s %s [x1,x2 %s]" % (nm, t, on), size | 0x3C200800 | hi | L | (2 << 16) | (opt << 13)
                            | (S << 12) | (1 << 5), "mem", 0))
    for opc, t in ((0, "s"), (1, "d"), (2, "q")):
        for load in (0, 1):
            nm = ("stp", "ldp")[load]
            for mode, imm in ((2, -2), (2, 1), (1, 2), (1, -4), (3, -1), (3, 2)):
                out.append(("%s %s mode %d %d" % (nm, t, mode, imm), (opc << 30) | 0x2C000000 | (mode << 23)
                            | (load << 22) | ((imm & 0x7F) << 15) | (1 << 10) | (1 << 5), "mem", 0))
    return out


# --- operands ---------------------------------------------------------------------------------------------------
def specials(F):
    mb, eb, bias = F
    top = mb + eb
    sgn = 1 << top
    inf = ((1 << eb) - 1) << mb
    one = bias << mb
    v = [0, inf, inf | (1 << (mb - 1)), inf | (1 << (mb - 1)) | 1, inf | 1, inf | ((1 << (mb - 1)) - 1),
         inf | 0x5A5, 1, (1 << mb) - 1, 1 << mb, inf - 1, one, one + 1, one - 1, one | (1 << (mb - 1)),
         (bias - 1) << mb, ((bias - 1) << mb) | 1, (bias + 1) << mb, ((bias + 1) << mb) | (1 << (mb - 1)),
         ((bias + 1) << mb) | (3 << (mb - 2)), (bias + 31) << mb, (bias + 32) << mb, (bias + 63) << mb,
         (bias + 64) << mb, ((bias + 30) << mb) | ((1 << mb) - 1), ((bias + 62) << mb) | ((1 << mb) - 1),
         ((bias + 31) << mb) | 1, ((bias + 63) << mb) | 1, (bias + mb) << mb, ((bias + mb) << mb) | 1,
         (bias - mb - 1) << mb, 1 << (mb - 1), (1 << (mb - 1)) | 1]
    return v + [x | sgn for x in v]


def rand_value(F, rnd):
    mb, eb, bias = F
    top = mb + eb
    k = rnd.random()
    if k < 0.25:
        return rnd.getrandbits(top + 1)
    if k < 0.35:
        return rnd.choice(specials(F))
    s = rnd.getrandbits(1) << top
    if k < 0.55:                                        # near 1, short fraction: sums land on halfway points
        ex = bias + rnd.randint(-30, 30)
        fr = rnd.getrandbits(rnd.randint(1, 6)) << (mb - rnd.randint(6, mb))
        return s | (ex << mb) | (fr & ((1 << mb) - 1))
    if k < 0.7:                                         # integers and halves around the conversions' limits
        ex = bias + rnd.randint(-2, 66)
        return s | (ex << mb) | (rnd.getrandbits(mb) & ~((1 << rnd.randint(0, mb)) - 1))
    if k < 0.8:                                         # subnormal and near the bottom
        ex = rnd.randint(0, 3)
        return s | (ex << mb) | rnd.getrandbits(mb)
    if k < 0.9:                                         # near the top
        ex = (1 << eb) - 2 - rnd.randint(0, 3)
        return s | (ex << mb) | rnd.getrandbits(mb)
    ex = bias + rnd.randint(-60, 60)
    return s | (ex << mb) | rnd.getrandbits(mb)


def rand_int(rnd):
    k = rnd.random()
    if k < 0.3:
        return rnd.getrandbits(64)
    if k < 0.5:
        return rnd.choice([0, 1, M64, 1 << 63, (1 << 63) - 1, 1 << 31, (1 << 31) - 1, 0xFFFFFFFF, 0x80000000,
                           (1 << 24) + 1, (1 << 24) + 3, (1 << 53) + 1, (1 << 53) + 3, (1 << 25) - 1, (1 << 54) - 1])
    n = rnd.randint(1, 64)
    v = rnd.getrandbits(n) | (1 << (n - 1))
    if rnd.random() < 0.5:
        v = (v >> 1 << 1) | 1                           # an odd tail: exactly halfway after rounding sometimes
    if rnd.random() < 0.5:
        v = (-v) & M64
    return v & M64


def cases_for(name, kind, typ, n, rnd):
    F = emu.FD if typ else emu.FS
    mask = M64 if typ else 0xFFFFFFFF
    out = []
    sp = specials(F)
    for i in range(n):
        rec = [0] * NREC
        if kind in ("fp1", "fp2", "fp3"):
            if i < len(sp) and kind != "fp3":           # every special against every other one in turn
                a = sp[i]
                b = sp[(i * 7 + 3) % len(sp)]
            else:
                a, b = rand_value(F, rnd), rand_value(F, rnd)
            c = rand_value(F, rnd)
            if kind == "fp3" and rnd.random() < 0.3:    # c near -(a * b): cancellation
                p = emu.fp_mul(a, b, F, 0)
                c = p ^ (1 << (F[0] + F[1])) ^ rnd.choice([0, 0, 1, 2, 3])
            if kind == "fp2" and rnd.random() < 0.2:    # close exponents
                b = (a & ~((1 << F[0]) - 1)) | rnd.getrandbits(F[0])
                b ^= rnd.getrandbits(1) << (F[0] + F[1])
            rec[0], rec[1], rec[2] = a & mask, b & mask, c & mask
        elif kind == "int":
            rec[3] = rand_int(rnd)
        elif kind == "mem":
            for j in range(4):                          # v0 and v1
                rec[j] = rnd.getrandbits(64)
            k = rnd.choice([0, 1, 2, 3, -1, -2, -3, -4])   # the index: every access stays in the buffer
            if "uxtw" in name:
                k = abs(k) % 4
            if "tw" in name:
                rec[5] = (rnd.getrandbits(32) << 32) | (k & 0xFFFFFFFF)
            else:
                rec[5] = k & M64
            for j in range(8, NREC):
                rec[j] = rnd.getrandbits(64)
        rec[4] = rnd.choice([0, 1, 2, 4, 6, 8, 9, 3, 15, 12]) << 28
        out.append(rec)
    return out


# --- the aarch64 program ----------------------------------------------------------------------------------------
def asm_source(ws):
    lines = ["\t.text"]
    for i, (_, w, kind, _) in enumerate(ws):
        lines += ["\t.globl t%d" % i, "\t.p2align 2", "t%d:" % i,
                  "\tmov x9, x0", "\tmov x10, x1"]
        if kind == "mem":
            lines += ["\tldr q0, [x9]", "\tldr q1, [x9, #16]",       # v0 = in[0..1], v1 = in[2..3]
                      "\tadd x1, x9, #128", "\tldr x2, [x9, #40]"]
        else:
            lines += ["\tldr d1, [x9]", "\tldr d2, [x9, #8]", "\tldr d3, [x9, #16]",
                      "\tldr x1, [x9, #24]", "\tldr x2, [x9, #40]",
                      "\tmovi v0.16b, #0xff"]
        lines += ["\tldr x11, [x9, #32]", "\tmsr nzcv, x11", "\tmov x0, #-1",
                  "\t.inst 0x%08x" % w,
                  "\tmrs x11, nzcv", "\tstr q0, [x10]", "\tstr x0, [x10, #16]", "\tstr x11, [x10, #24]"]
        if kind == "mem":
            lines += ["\tadd x12, x9, #128", "\tsub x12, x1, x12", "\tstr x12, [x10, #32]",
                      "\tstr q1, [x10, #40]"]
            for j in range(0, 128, 16):
                lines += ["\tldr q4, [x9, #%d]" % (64 + j), "\tstr q4, [x10, #%d]" % (64 + j)]
        else:
            lines += ["\tstr x1, [x10, #32]"]
        lines += ["\tret"]
    lines += ["\t.section .rodata", "\t.globl tests", "\t.p2align 3", "tests:"]
    lines += ["\t.quad t%d" % i for i in range(len(ws))]
    return "\n".join(lines) + "\n"


C_DRIVER = r"""
#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef void (*fn)(uint64_t *, uint64_t *);
extern fn tests[];
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "rb"), *g = fopen(argv[2], "wb");
    uint32_t k; uint64_t in[24], out[24];
    while (fread(&k, 4, 1, f) == 1 && fread(in, 8, 24, f) == 24) {
        memset(out, 0, sizeof out);
        tests[k](in, out);
        fwrite(out, 8, 24, g);
    }
    fclose(g);
    return 0;
}
"""


def wsl_path(p):
    p = os.path.abspath(p).replace("\\", "/")
    return "/mnt/%s%s" % (p[0].lower(), p[2:])


# --- the emulator side ------------------------------------------------------------------------------------------
CODE = 0x1000
DATA = 0x20000


def emulate(w, kind, rec, cpu, mem):
    out = [0] * NREC
    cpu.vr = [0] * 32
    cpu.x = [0] * 31
    cpu.n, cpu.z, cpu.c, cpu.v = (rec[4] >> 31) & 1, (rec[4] >> 30) & 1, (rec[4] >> 29) & 1, (rec[4] >> 28) & 1
    if kind == "mem":
        cpu.vr[0] = rec[0] | (rec[1] << 64)
        cpu.vr[1] = rec[2] | (rec[3] << 64)
        cpu.x[1] = DATA + 128
        mem.put(DATA, b"".join(struct.pack("<Q", v) for v in rec))
    else:
        cpu.vr[1], cpu.vr[2], cpu.vr[3] = rec[0], rec[1], rec[2]
        cpu.vr[0] = (1 << 128) - 1
        cpu.x[1] = rec[3]
    cpu.x[2] = rec[5]
    cpu.x[0] = M64
    mem.write(CODE, 4, w)
    cpu.pc = CODE
    cpu.step()
    out[0], out[1] = cpu.vr[0] & M64, cpu.vr[0] >> 64
    out[2] = cpu.x[0]
    out[3] = (cpu.n << 31) | (cpu.z << 30) | (cpu.c << 29) | (cpu.v << 28)
    if kind == "mem":
        out[4] = (cpu.x[1] - (DATA + 128)) & M64
        out[5], out[6] = cpu.vr[1] & M64, cpu.vr[1] >> 64
        buf = mem.bytes_at(DATA + 64, 128)
        for j in range(16):
            out[8 + j] = struct.unpack_from("<Q", buf, 8 * j)[0]
    else:
        out[4] = cpu.x[1]
    return out


PRINTF_C = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "r"), *g = fopen(argv[2], "w");
    char line[512], *spec;
    unsigned long long b;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\n")] = 0;
        if (line[0] == 'p') {
            double d;
            b = strtoull(line + 2, &spec, 16);
            spec++;
            memcpy(&d, &b, 8);
            fprintf(g, "[");
            fprintf(g, spec, d);
            fprintf(g, "]\n");
        } else {
            char *end;
            double d = strtod(line + 2, &end);
            memcpy(&b, &d, 8);
            fprintf(g, "%016llx %d\n", b, (int)(end - (line + 2)));
        }
    }
    fclose(g);
    return 0;
}
"""


def printf_cases(n, rnd):
    out = []
    for i in range(n):
        conv = rnd.choice("fFeEgGaA")
        spec = "%" + "".join(rnd.sample("-+ 0#", rnd.randint(0, 2)))
        if rnd.random() < 0.6:
            spec += str(rnd.randint(1, 30))
        if rnd.random() < 0.7:
            spec += "." + str(rnd.randint(0, 20 if conv not in "aA" else 15))
        spec += conv
        out.append((spec, rand_value(emu.FD, rnd)))
    return out


def strtod_cases(n, rnd):
    out = ["0", "-0", "1e400", "-1e-400", "4.9e-324", "2.4703282292062328e-324", "inf", "-Infinity", "nan",
           "nan(123)x", "0x1.8p3", "0X.8P-2", "0x1p-1075", "0x", "  +.5e+3e", "1.", ".", "e5", "0x1.fffffffffffff8p0",
           "9007199254740993", "1.7976931348623158e308", "1.7976931348623159e308", "123abc"]
    while len(out) < n:
        if rnd.random() < 0.5:
            f = emu.bits_to_double(rand_value(emu.FD, rnd))
            if f != f or f in (float("inf"), float("-inf")):
                continue
            out.append(rnd.choice(["%.17g", "%.20e", "%.5g", "%.30f"]) % f)
        else:
            digits = "".join(rnd.choice("0123456789") for _ in range(rnd.randint(1, 25)))
            k = rnd.randint(0, len(digits))
            out.append("%s%s.%se%d" % (rnd.choice(["", "-", "+"]), digits[:k], digits[k:], rnd.randint(-330, 310)))
    return out


def check_printf(d, n, rnd):
    pc, sc = printf_cases(n, rnd), strtod_cases(n, rnd)
    with open(os.path.join(d, "p.txt"), "w", newline="\n") as f:
        for spec, b in pc:
            f.write("p %x %s\n" % (b, spec))
        for t in sc:
            f.write("s %s\n" % t)
    open(os.path.join(d, "p.c"), "w", newline="\n").write(PRINTF_C)
    cmd = "cd %s && gcc -O0 p.c -o p && ./p p.txt pout.txt" % wsl_path(d)
    if subprocess.run(["wsl", "bash", "-c", cmd], env=dict(os.environ, MSYS_NO_PATHCONV="1")).returncode:
        print("building or running the printf program failed")
        return 1
    want = open(os.path.join(d, "pout.txt"), "rb").read().decode("latin-1").split("\n")
    bad = 0
    for i, (spec, b) in enumerate(pc):
        got = "[" + emu.format_double(spec[:-1], spec[-1], b) + "]"
        if got != want[i]:
            bad += 1
            if bad <= 10:
                print("printf %s %016x: glibc %s, emulator %s" % (spec, b, want[i], got))
    for i, t in enumerate(sc):
        f, used = emu.c_strtod(t.encode())
        got = "%016x %d" % (f, used)
        if got != want[len(pc) + i]:
            bad += 1
            if bad <= 10:
                print("strtod %r: glibc %s, emulator %s" % (t, want[len(pc) + i], got))
    print("printf %d cases, strtod %d cases: %s" % (len(pc), len(sc), "%d differ" % bad if bad else "all the same"))
    return bad


def check_literal():
    """ldr s/d/q literal, forwards and backwards"""
    mem = emu.Memory()
    mem.add(CODE, 0x100)
    cpu = emu.Cpu(mem)
    pat = bytes(range(0x11, 0x11 + 0x40))
    bad = 0
    for opc, size in ((0, 4), (1, 8), (2, 16)):
        for off in (8, -8, 16):
            mem.put(CODE, pat + pat + pat)
            w = (opc << 30) | 0x1C000000 | (((off // 4) & 0x7FFFF) << 5) | 5
            pc = CODE + 0x40
            mem.write(pc, 4, w)
            cpu.vr[5] = (1 << 128) - 1
            cpu.pc = pc
            cpu.step()
            want = int.from_bytes(mem.bytes_at(pc + off, size), "little")
            if cpu.vr[5] != want or cpu.pc != pc + 4:
                bad += 1
                print("ldr literal opc %d offset %d: %x, %x wanted" % (opc, off, cpu.vr[5], want))
    print("ldr literal 9 cases: %s" % ("%d differ" % bad if bad else "all the same"))
    return bad


def main():
    argv = sys.argv[1:]
    n, seed, keep = 600, 1, None
    while argv:
        a = argv.pop(0)
        if a == "--cases":
            n = int(argv.pop(0))
        elif a == "--seed":
            seed = int(argv.pop(0))
        elif a == "--keep":
            keep = argv.pop(0)
        else:
            print(__doc__)
            sys.exit(2)
    rnd = random.Random(seed)
    ws = words()
    d = keep or tempfile.mkdtemp(prefix="a64fp")
    os.makedirs(d, exist_ok=True)
    open(os.path.join(d, "t.s"), "w", newline="\n").write(asm_source(ws))
    open(os.path.join(d, "drv.c"), "w", newline="\n").write(C_DRIVER)
    allcases = []
    for i, (name, w, kind, typ) in enumerate(ws):
        for rec in cases_for(name, kind, typ, n if kind != "mem" else max(20, n // 10), rnd):
            allcases.append((i, rec))
    with open(os.path.join(d, "in.bin"), "wb") as f:
        for i, rec in allcases:
            f.write(struct.pack("<I", i) + b"".join(struct.pack("<Q", v & M64) for v in rec))
    wd = wsl_path(d)
    cmd = ("cd %s && aarch64-linux-gnu-gcc -O0 -static drv.c t.s -o t && "
           "qemu-aarch64 -L /usr/aarch64-linux-gnu ./t in.bin out.bin" % wd)
    r = subprocess.run(["wsl", "bash", "-c", cmd], env=dict(os.environ, MSYS_NO_PATHCONV="1"))
    if r.returncode:
        print("building or running the aarch64 program failed")
        sys.exit(1)
    data = open(os.path.join(d, "out.bin"), "rb").read()
    if len(data) != 8 * NREC * len(allcases):
        print("out.bin: %d records, %d wanted" % (len(data) // (8 * NREC), len(allcases)))
        sys.exit(1)
    mem = emu.Memory()
    mem.add(CODE, 0x100)
    mem.add(DATA, 0x200)
    cpu = emu.Cpu(mem)
    bad = {}
    count = {}
    for c, (i, rec) in enumerate(allcases):
        name, w, kind, _ = ws[i]
        want = list(struct.unpack_from("<%dQ" % NREC, data, 8 * NREC * c))
        if kind != "mem":
            want[5:8] = [0, 0, 0]
            want[8:] = [0] * 16
        group = name.split()[0]
        count[group] = count.get(group, 0) + 1
        try:
            got = emulate(w, kind, rec, cpu, mem)
        except emu.Fault as e:
            got = str(e)
        if got != want:
            bad.setdefault(name, []).append((rec, want, got))
    total = sum(count.values())
    for group in sorted(count):
        print("%-8s %6d cases" % (group, count[group]))
    print("%d instruction words, %d cases" % (len(ws), total))
    if bad:
        for name, lst in sorted(bad.items()):
            rec, want, got = lst[0]
            print("DIFFERENT %s (%d of them), e.g. in %s" % (name, len(lst), " ".join("%x" % v for v in rec[:6])))
            print("   real     %s" % " ".join("%x" % v for v in want[:8]))
            print("   emulator %s" % (got if isinstance(got, str) else " ".join("%x" % v for v in got[:8])))
        print("%d instruction words differ" % len(bad))
        sys.exit(1)
    print("all the same")
    if check_printf(d, max(2000, n), rnd) + check_literal():
        sys.exit(1)
    if not keep:
        import shutil
        shutil.rmtree(d, ignore_errors=True)


if __name__ == "__main__":
    main()
