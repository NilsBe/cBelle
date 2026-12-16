"""A program of cbelle for Windows on ARM64 (--target windows-arm64), run without such a computer: the exe (PE32+) in an
emulator of the A64 instructions cbelle writes, the functions of the DLLs it imports as Python functions: the console
(GetStdHandle, WriteFile, ReadFile), files in the current folder (CreateFileA, ReadFile, WriteFile, GetFileSize,
SetFilePointer, CloseHandle, DeleteFileA, MoveFileExA, DuplicateHandle, GetCurrentDirectoryA), the heap, the command
line, the time (from the steps: 1000 a millisecond, from 1000000 on; the time of day of the PC), ExitProcess; of
msvcrt.dll printf, sprintf (also %f %F %e %E %g %G %a %A: a double behind ... comes in x1..x7 and on the stack as 64
bits, as Windows on ARM64 passes it), strlen, fflush, malloc, calloc, realloc, free, strtod, atof and sqrt, floor,
ceil, fabs, pow, sin, cos, exp, log, fmod (doubles in d0, d1, the result in d0; through Python's math, for tests); of
user32.dll CharUpperA. Its output goes to stdout as it is (the bytes), its error output to stderr; the exit code is
the code of the program. A function it does not know ends the run with a message (exit code 99).

Floating point: the 32 SIMD&FP registers V0-V31 (128 bits; a scalar write clears the bits above it), the scalar single
and double instructions exactly as the Arm ARM says with FPCR = 0 (round to nearest even, NaNs propagated, no flush to
zero; FCMP sets NZCV): FMOV (register, immediate, to and from W/X), FADD, FSUB, FMUL, FDIV, FNMUL, FNEG, FABS, FSQRT,
FMADD, FMSUB, FNMADD, FNMSUB (one rounding), FMAX, FMIN, FMAXNM, FMINNM, FCMP, FCMPE, FCCMP, FCCMPE, FCSEL, SCVTF,
UCVTF, FCVTNS/NU/PS/PU/MS/MU/ZS/ZU/AS/AU (saturating, NaN gives 0), FCVT (single <-> double), FRINTN/P/M/Z/A/X/I; loads
and stores of B, H, S, D and Q registers (LDR/STR unsigned offset, pre/post index, register offset, LDUR/STUR, LDP/STP,
LDR literal). Not there: half precision, fixed point conversions, vector instructions, MSR/MRS of FPCR and FPSR
(no exception flags). tools/test_a64_fp.py checks them against qemu-aarch64.

    python a64_emu.py <program.exe> [<argument> ...] [--steps N]

As Windows does for an exe that does not say "large address aware", everything is below 2 GB: the exe from
0x00400000, the stack below 0x00300000, the heap from 0x10000000.
"""
import math
import os
import re
import struct
import sys
import time

IMAGE = 0x00400000
STACK_LOW, STACK_TOP = 0x00100000, 0x00300000
CMDLINE = 0x00380000
HEAP = 0x10000000
API = 0x7F000000            # the functions of the DLLs: 16 bytes each from here
M64 = (1 << 64) - 1
M32 = 0xFFFFFFFF


class Ended(Exception):
    def __init__(self, code):
        self.code = code


class Fault(Exception):
    pass


def sx(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v >> (bits - 1) else v


# --- IEEE 754 on bit patterns, exactly as the Arm ARM pseudocode does it (FPCR.DN = FZ = AH = 0) ---------------------
# A value is its bits (an int); a format is (fraction bits, exponent bits, bias). Every result is computed exactly with
# integers (value = n * 2^e) and rounded once, so single precision is never rounded twice.
FS = (23, 8, 127)
FD = (52, 11, 1023)
RNE, RP, RM, RZ, RNA = 0, 1, 2, 3, 4                    # FPCR.RMode order, then ties away (FCVTA*, FRINTA)
ZERO, NUM, INF, QNAN, SNAN = 0, 1, 2, 3, 4


def fp_unpack(b, F):
    """(kind, sign, n, e): the value is (-1)^sign * n * 2^e"""
    mb, eb, bias = F
    sign = b >> (mb + eb)
    ex = (b >> mb) & ((1 << eb) - 1)
    fr = b & ((1 << mb) - 1)
    if ex == (1 << eb) - 1:
        if fr == 0:
            return INF, sign, 0, 0
        return (QNAN if fr >> (mb - 1) else SNAN), sign, 0, 0
    if ex == 0:
        if fr == 0:
            return ZERO, sign, 0, 0
        return NUM, sign, fr, 1 - bias - mb
    return NUM, sign, fr | (1 << mb), ex - bias - mb


def fp_inf(sign, F):
    return (sign << (F[0] + F[1])) | (((1 << F[1]) - 1) << F[0])


def fp_zero(sign, F):
    return sign << (F[0] + F[1])


def fp_dnan(F):
    return (((1 << F[1]) - 1) << F[0]) | (1 << (F[0] - 1))


def fp_quiet(b, F):
    return b | (1 << (F[0] - 1))


def _round_up(q, r, half, sign, rm):
    """the rounding decision: q kept, r the bits cut off, half their halfway value"""
    if not r:
        return 0
    if rm == RNE:
        return int(r > half or (r == half and q & 1))
    if rm == RNA:
        return int(r >= half)
    if rm == RP:
        return int(not sign)
    if rm == RM:
        return sign
    return 0


def fp_round(sign, n, e, F, rm):
    """(-1)^sign * n * 2^e (n > 0) rounded into the format F"""
    mb, eb, bias = F
    emin = 1 - bias
    q = max(n.bit_length() - 1 + e, emin) - mb          # the exponent of the last bit kept
    sh = q - e
    if sh <= 0:
        mant = n << -sh
    else:
        mant = n >> sh
        mant += _round_up(mant, n & ((1 << sh) - 1), 1 << (sh - 1), sign, rm)
        if mant >> (mb + 1):
            mant >>= 1
            q += 1
    if mant >> mb:
        be = q + mb + bias
        if be >= (1 << eb) - 1:                         # overflow: infinity or the largest number
            if rm in (RNE, RNA) or (rm == RP and not sign) or (rm == RM and sign):
                return fp_inf(sign, F)
            return (sign << (mb + eb)) | (((1 << eb) - 2) << mb) | ((1 << mb) - 1)
        return (sign << (mb + eb)) | (be << mb) | (mant - (1 << mb))
    return (sign << (mb + eb)) | mant                   # subnormal


def fp_round_int(sign, n, e, rm):
    """the magnitude of n * 2^e rounded to an integer"""
    if e >= 0:
        return n << e
    sh = -e
    q = n >> sh
    return q + _round_up(q, n & ((1 << sh) - 1), 1 << (sh - 1), sign, rm)


def fp_nans(F, *ops):
    """FPProcessNaNs: the first signaling NaN made quiet, else the first quiet NaN; None without a NaN"""
    for b, k in ops:
        if k == SNAN:
            return fp_quiet(b, F)
    for b, k in ops:
        if k == QNAN:
            return b
    return None


def fp_add(a, b, F, rm, sub=False):
    ka, sa, na, ea = fp_unpack(a, F)
    kb, sb, nb, eb = fp_unpack(b, F)
    if ka >= QNAN or kb >= QNAN:
        return fp_nans(F, (a, ka), (b, kb))
    if sub:
        sb ^= 1
    if ka == INF or kb == INF:
        if ka == INF and kb == INF and sa != sb:
            return fp_dnan(F)
        return fp_inf(sa if ka == INF else sb, F)
    if ka == ZERO and kb == ZERO and sa == sb:
        return fp_zero(sa, F)
    e = min(ea, eb)
    s = (-1 if sa else 1) * (na << (ea - e)) + (-1 if sb else 1) * (nb << (eb - e))
    if s == 0:
        return fp_zero(int(rm == RM), F)
    return fp_round(int(s < 0), abs(s), e, F, rm)


def fp_mul(a, b, F, rm):
    ka, sa, na, ea = fp_unpack(a, F)
    kb, sb, nb, eb = fp_unpack(b, F)
    if ka >= QNAN or kb >= QNAN:
        return fp_nans(F, (a, ka), (b, kb))
    s = sa ^ sb
    if (ka == INF and kb == ZERO) or (ka == ZERO and kb == INF):
        return fp_dnan(F)
    if ka == INF or kb == INF:
        return fp_inf(s, F)
    if ka == ZERO or kb == ZERO:
        return fp_zero(s, F)
    return fp_round(s, na * nb, ea + eb, F, rm)


def fp_div(a, b, F, rm):
    ka, sa, na, ea = fp_unpack(a, F)
    kb, sb, nb, eb = fp_unpack(b, F)
    if ka >= QNAN or kb >= QNAN:
        return fp_nans(F, (a, ka), (b, kb))
    s = sa ^ sb
    if (ka == INF and kb == INF) or (ka == ZERO and kb == ZERO):
        return fp_dnan(F)
    if ka == INF or kb == ZERO:
        return fp_inf(s, F)
    if ka == ZERO or kb == INF:
        return fp_zero(s, F)
    sh = max(0, F[0] + 4 + nb.bit_length() - na.bit_length())
    q, r = divmod(na << sh, nb)                         # at least 2 bits more than the format keeps
    return fp_round(s, (q << 1) | (r != 0), ea - eb - sh - 1, F, rm)   # and one sticky bit


def fp_sqrt(a, F, rm):
    k, s, n, e = fp_unpack(a, F)
    if k >= QNAN:
        return fp_nans(F, (a, k))
    if k == ZERO:
        return a
    if s:
        return fp_dnan(F)
    if k == INF:
        return a
    sh = max(0, 2 * (F[0] + 4) - n.bit_length())
    if (e - sh) & 1:
        sh += 1
    n <<= sh
    r = math.isqrt(n)
    return fp_round(0, (r << 1) | (r * r != n), (e - sh) // 2 - 1, F, rm)


def fp_muladd(c, a, b, F, rm):
    """FPMulAdd: c + a * b with one rounding (the callers negate the operands for FMSUB, FNMADD, FNMSUB)"""
    kc, sc, nc, ec = fp_unpack(c, F)
    ka, sa, na, ea = fp_unpack(a, F)
    kb, sb, nb, eb = fp_unpack(b, F)
    inv_prod = (ka == INF and kb == ZERO) or (ka == ZERO and kb == INF)
    if kc >= QNAN or ka >= QNAN or kb >= QNAN:
        if kc == QNAN and inv_prod:
            return fp_dnan(F)
        return fp_nans(F, (c, kc), (a, ka), (b, kb))
    sp = sa ^ sb
    infp = ka == INF or kb == INF
    zerop = ka == ZERO or kb == ZERO
    if inv_prod or (kc == INF and infp and sc != sp):
        return fp_dnan(F)
    if kc == INF:
        return fp_inf(sc, F)
    if infp:
        return fp_inf(sp, F)
    if kc == ZERO and zerop and sc == sp:
        return fp_zero(sc, F)
    if zerop:
        np_, ep = 0, ec
    else:
        np_, ep = na * nb, ea + eb
    e = min(ec, ep)
    s = (-1 if sc else 1) * (nc << (ec - e)) + (-1 if sp else 1) * (np_ << (ep - e))
    if s == 0:
        return fp_zero(int(rm == RM), F)
    return fp_round(int(s < 0), abs(s), e, F, rm)


def fp_key(b, F):
    """an int that orders the values (not NaN) as numbers; both zeros give 0"""
    top = F[0] + F[1]
    m = b & ((1 << top) - 1)
    return -m if b >> top else m


def fp_minmax(a, b, F, is_max, num):
    ka = fp_unpack(a, F)[0]
    kb = fp_unpack(b, F)[0]
    if num:                                             # FMAXNM, FMINNM: one quiet NaN gives way to a number
        far = fp_inf(int(is_max), F)
        if ka == QNAN and kb != QNAN:
            a, ka = far, INF
        elif kb == QNAN and ka != QNAN:
            b, kb = far, INF
    if ka >= QNAN or kb >= QNAN:
        return fp_nans(F, (a, ka), (b, kb))
    x, y = fp_key(a, F), fp_key(b, F)
    if x == y:                                          # equal, or +0 and -0: max gives +0, min -0
        sign = (a | b) if not is_max else (a & b)
        return a if a == b else fp_zero((sign >> (F[0] + F[1])) & 1, F)
    return a if (x > y) == is_max else b


def fp_compare(a, b, F):
    """NZCV of FCMP"""
    ka = fp_unpack(a, F)[0]
    kb = fp_unpack(b, F)[0]
    if ka >= QNAN or kb >= QNAN:
        return 0b0011
    x, y = fp_key(a, F), fp_key(b, F)
    if x == y:
        return 0b0110
    return 0b1000 if x < y else 0b0010


def fp_convert(a, F, T, rm):
    """FCVT between single and double"""
    k, s, n, e = fp_unpack(a, F)
    if k >= QNAN:
        a = fp_quiet(a, F)
        frac = a & ((1 << (F[0] - 1)) - 1)              # the payload below the quiet bit, its top bits kept
        frac = frac << (T[0] - F[0]) if T[0] > F[0] else frac >> (F[0] - T[0])
        return fp_inf(s, T) | (1 << (T[0] - 1)) | frac
    if k == INF:
        return fp_inf(s, T)
    if k == ZERO:
        return fp_zero(s, T)
    return fp_round(s, n, e, T, rm)


def fp_to_int(a, F, rm, bits, unsigned):
    """FCVT[NPMZA][SU]: rounded and saturated; a NaN gives 0"""
    k, s, n, e = fp_unpack(a, F)
    if k >= QNAN or k == ZERO:
        return 0
    lo, hi = (0, (1 << bits) - 1) if unsigned else (-(1 << (bits - 1)), (1 << (bits - 1)) - 1)
    if k == INF:
        v = lo if s else hi
    else:
        v = fp_round_int(s, n, e, rm)
        v = max(lo, min(hi, -v if s else v))
    return v & ((1 << bits) - 1)


def fp_from_int(v, F, rm):
    if v == 0:
        return 0
    return fp_round(int(v < 0), abs(v), 0, F, rm)


def fp_rint(a, F, rm):
    """FRINT*: rounded to an integral value in the same format"""
    k, s, n, e = fp_unpack(a, F)
    if k >= QNAN:
        return fp_nans(F, (a, k))
    if k != NUM or e >= 0:
        return a
    v = fp_round_int(s, n, e, rm)
    return fp_round(s, v, 0, F, rm) if v else fp_zero(s, F)


def fp_expand_imm(imm8, F):
    """VFPExpandImm of FMOV #imm"""
    mb, eb, _ = F
    b6 = (imm8 >> 6) & 1
    ex = ((b6 ^ 1) << (eb - 1)) | ((((1 << (eb - 3)) - 1) if b6 else 0) << 2) | ((imm8 >> 4) & 3)
    return ((imm8 >> 7) << (mb + eb)) | (ex << mb) | ((imm8 & 15) << (mb - 4))


def bits_to_double(b):
    return struct.unpack("<d", struct.pack("<Q", b & M64))[0]


def double_to_bits(f):
    return struct.unpack("<Q", struct.pack("<d", f))[0]


class Memory:
    """pieces of memory: [base, bytearray]; the heap grows"""

    def __init__(self):
        self.pieces = []
        self.last = None

    def add(self, base, size):
        p = [base, bytearray(size)]
        self.pieces.append(p)
        return p

    def find(self, a, n):
        p = self.last
        if p and p[0] <= a and a + n <= p[0] + len(p[1]):
            return p
        for p in self.pieces:
            if p[0] <= a and a + n <= p[0] + len(p[1]):
                self.last = p
                return p
        raise Fault("no memory at 0x%x (%d bytes)" % (a, n))

    def read(self, a, n):
        p = self.find(a, n)
        o = a - p[0]
        return int.from_bytes(p[1][o:o + n], "little")

    def write(self, a, n, v):
        p = self.find(a, n)
        o = a - p[0]
        p[1][o:o + n] = (v & ((1 << (8 * n)) - 1)).to_bytes(n, "little")

    def bytes_at(self, a, n):
        p = self.find(a, n)
        o = a - p[0]
        return bytes(p[1][o:o + n])

    def put(self, a, bs):
        p = self.find(a, len(bs))
        o = a - p[0]
        p[1][o:o + len(bs)] = bs

    def text(self, a):
        s = bytearray()
        while True:
            c = self.read(a, 1)
            if c == 0:
                return bytes(s)
            s.append(c)
            a += 1


class Cpu:
    def __init__(self, mem):
        self.m = mem
        self.x = [0] * 31
        self.sp = 0
        self.pc = 0
        self.n = self.z = self.c = self.v = 0
        self.vr = [0] * 32                  # V0-V31, 128 bits each; a scalar write clears the bits above it
        self.fpcr = 0                       # round to nearest even, no default NaN, no flush to zero
        self.steps = 0

    # registers: 31 is sp or zr
    def get(self, r, sp=False):
        if r == 31:
            return self.sp if sp else 0
        return self.x[r]

    def set(self, r, v, sf, sp=False):
        v &= M64 if sf else M32
        if r == 31:
            if sp:
                self.sp = v
            return
        self.x[r] = v

    def flags_add(self, a, b, carry, bits):
        mask = (1 << bits) - 1
        u = (a & mask) + (b & mask) + carry
        s = sx(a, bits) + sx(b, bits) + carry
        r = u & mask
        self.n = r >> (bits - 1)
        self.z = int(r == 0)
        self.c = int(u > mask)
        self.v = int(s != sx(r, bits))
        return r

    def cond(self, c):
        n, z, cf, v = self.n, self.z, self.c, self.v
        t = c >> 1
        if t == 0:
            r = z == 1
        elif t == 1:
            r = cf == 1
        elif t == 2:
            r = n == 1
        elif t == 3:
            r = v == 1
        elif t == 4:
            r = cf == 1 and z == 0
        elif t == 5:
            r = n == v
        elif t == 6:
            r = n == v and z == 0
        else:
            r = True
        if c & 1 and c != 15:
            r = not r
        return r

    def shift(self, v, typ, k, bits):
        mask = (1 << bits) - 1
        v &= mask
        if typ == 0:
            return (v << k) & mask
        if typ == 1:
            return v >> k
        if typ == 2:
            return (sx(v, bits) >> k) & mask
        return ((v >> k) | (v << (bits - k))) & mask

    def step(self):
        pc = self.pc
        w = self.m.read(pc, 4)
        self.pc = pc + 4
        self.steps += 1
        sf = w >> 31
        bits = 64 if sf else 32
        rd = w & 31
        rn = (w >> 5) & 31
        rm = (w >> 16) & 31
        # branches
        if (w & 0x7C000000) == 0x14000000:              # b, bl
            if w >> 31:
                self.x[30] = pc + 4
            self.pc = pc + 4 * sx(w, 26)
            return
        if (w & 0x7E000000) == 0x34000000:              # cbz, cbnz
            v = self.get(rd) & (M64 if sf else M32)
            if (v == 0) != bool((w >> 24) & 1):
                self.pc = pc + 4 * sx(w >> 5, 19)
            return
        if (w & 0xFF000010) == 0x54000000:              # b.cond
            if self.cond(w & 15):
                self.pc = pc + 4 * sx(w >> 5, 19)
            return
        if (w & 0xFFFFFC1F) == 0xD63F0000:              # blr
            t = self.get(rn)
            self.x[30] = pc + 4
            self.pc = t
            return
        if (w & 0xFFFFFC1F) in (0xD65F0000, 0xD61F0000):    # ret, br
            self.pc = self.get(rn)
            return
        # adr, adrp
        if (w & 0x1F000000) == 0x10000000:
            imm = sx(((w >> 5) & 0x7FFFF) << 2 | ((w >> 29) & 3), 21)
            if w >> 31:
                v = (pc & ~0xFFF) + (imm << 12)
            else:
                v = pc + imm
            self.set(rd, v, 1)
            return
        # add / sub (immediate)
        if (w & 0x1F000000) == 0x11000000:
            imm = ((w >> 10) & 0xFFF) << (12 if (w >> 22) & 1 else 0)
            op, s = (w >> 30) & 1, (w >> 29) & 1
            a = self.get(rn, sp=True)
            if s:
                r = self.flags_add(a, (~imm if op else imm), op, bits)
                self.set(rd, r, sf)
            else:
                self.set(rd, a - imm if op else a + imm, sf, sp=True)
            return
        # logical (shifted register)
        if (w & 0x1F000000) == 0x0A000000:
            b = self.shift(self.get(rm), (w >> 22) & 3, (w >> 10) & 63, bits)
            if (w >> 21) & 1:
                b = ~b & ((1 << bits) - 1)
            a = self.get(rn)
            opc = (w >> 29) & 3
            r = [a & b, a | b, a ^ b, a & b][opc]
            if opc == 3:
                r &= (1 << bits) - 1
                self.n, self.z, self.c, self.v = r >> (bits - 1), int(r == 0), 0, 0
            self.set(rd, r, sf)
            return
        # add / sub (shifted register)
        if (w & 0x1F200000) == 0x0B000000:
            b = self.shift(self.get(rm), (w >> 22) & 3, (w >> 10) & 63, bits)
            op, s = (w >> 30) & 1, (w >> 29) & 1
            a = self.get(rn)
            if s:
                r = self.flags_add(a, (~b if op else b), op, bits)
            else:
                r = a - b if op else a + b
            self.set(rd, r, sf)
            return
        # data processing, 2 sources: udiv, sdiv, lslv, lsrv, asrv
        if (w & 0x7FE00000) == 0x1AC00000:
            mask = (1 << bits) - 1
            a, b = self.get(rn) & mask, self.get(rm) & mask
            o = (w >> 10) & 63
            if o == 2:
                r = a // b if b else 0
            elif o == 3:
                sa, sb = sx(a, bits), sx(b, bits)
                r = 0 if sb == 0 else abs(sa) // abs(sb) * (1 if (sa < 0) == (sb < 0) else -1)
            elif o in (8, 9, 10, 11):
                r = self.shift(a, o - 8, b % bits, bits)
            else:
                raise Fault("data processing 0x%08x" % w)
            self.set(rd, r, sf)
            return
        # madd, msub
        if (w & 0x7F000000) == 0x1B000000 and (w >> 21) & 7 == 0:
            p = self.get(rn) * self.get(rm)
            ra = self.get((w >> 10) & 31)
            self.set(rd, ra - p if (w >> 15) & 1 else ra + p, sf)
            return
        # csel, csinc, csinv, csneg
        if (w & 0x1FE00000) == 0x1A800000:
            op, op2 = (w >> 30) & 1, (w >> 10) & 1
            if self.cond((w >> 12) & 15):
                r = self.get(rn)
            else:
                r = self.get(rm)
                if op and op2:
                    r = -r                              # csneg
                elif op:
                    r = ~r                              # csinv
                elif op2:
                    r = r + 1                           # csinc
            self.set(rd, r, sf)
            return
        # sbfm, ubfm (lsl, lsr, asr by a number)
        if (w & 0x1F800000) == 0x13000000:
            opc = (w >> 29) & 3
            immr, imms = (w >> 16) & 63, (w >> 10) & 63
            mask = (1 << bits) - 1
            src = self.get(rn) & mask
            if imms >= immr:
                width = imms - immr + 1
                f = (src >> immr) & ((1 << width) - 1)
                if opc == 0 and (f >> (width - 1)) & 1:
                    f -= 1 << width
            else:
                width = imms + 1
                f = (src & ((1 << width) - 1)) << (bits - immr)
                if opc == 0 and (src >> imms) & 1:
                    f -= 1 << (width + bits - immr)
            if opc not in (0, 2):
                raise Fault("bitfield 0x%08x" % w)
            self.set(rd, f, sf)
            return
        # movn, movz, movk
        if (w & 0x1F800000) == 0x12800000:
            opc = (w >> 29) & 3
            hw = (w >> 21) & 3
            imm = ((w >> 5) & 0xFFFF) << (16 * hw)
            if opc == 0:
                r = ~imm
            elif opc == 2:
                r = imm
            elif opc == 3:
                r = (self.get(rd) & ~(0xFFFF << (16 * hw))) | imm
            else:
                raise Fault("move wide 0x%08x" % w)
            self.set(rd, r, sf)
            return
        # ldp, stp (64 bits)
        if (w & 0x3A000000) == 0x28000000:
            if (w >> 26) & 1:
                self.fp_pair(w)
                return
            if (w >> 30) != 2:
                raise Fault("ldp/stp 0x%08x" % w)
            mode = (w >> 23) & 3
            off = 8 * sx(w >> 15, 7)
            base = self.get(rn, sp=True)
            a = base + off if mode in (2, 3) else base
            rt2 = (w >> 10) & 31
            if (w >> 22) & 1:
                v1, v2 = self.m.read(a, 8), self.m.read(a + 8, 8)
                self.set(rd, v1, 1)
                self.set(rt2, v2, 1)
            else:
                self.m.write(a, 8, self.get(rd))
                self.m.write(a + 8, 8, self.get(rt2))
            if mode in (1, 3):
                self.set(rn, base + off, 1, sp=True)
            return
        # loads and stores of one register
        if (w & 0x3B000000) in (0x39000000, 0x38000000):
            size = 1 << (w >> 30)
            opc = (w >> 22) & 3
            if (w >> 26) & 1:
                self.fp_load_store(w)
                return
            base = self.get(rn, sp=True)
            write_back = None
            if (w & 0x3B000000) == 0x39000000:          # unsigned offset
                a = base + size * ((w >> 10) & 0xFFF)
            elif (w >> 21) & 1:                         # register offset
                if (w >> 10) & 3 != 2:
                    raise Fault("load/store 0x%08x" % w)
                opt = (w >> 13) & 7
                off = self.get(rm)
                if opt == 2:
                    off &= M32
                elif opt == 6:
                    off = sx(off, 32)
                if (w >> 12) & 1:
                    off <<= w >> 30
                a = base + off
            else:
                imm = sx(w >> 12, 9)
                mode = (w >> 10) & 3
                if mode == 1:                           # post
                    a, write_back = base, base + imm
                elif mode == 3:                         # pre
                    a = write_back = base + imm
                elif mode == 0:
                    a = base + imm
                else:
                    raise Fault("load/store 0x%08x" % w)
            a &= M64
            if opc == 0:
                self.m.write(a, size, self.get(rd))
            else:
                v = self.m.read(a, size)
                if opc == 1:
                    self.set(rd, v, size == 8)
                else:
                    self.set(rd, sx(v, 8 * size), opc == 2)
            if write_back is not None:
                self.set(rn, write_back, 1, sp=True)
            return
        if (w & 0x5E000000) == 0x1E000000:              # floating point (scalar)
            self.fp(w)
            return
        if (w & 0x3F000000) == 0x1C000000:              # ldr s/d/q, literal
            size = 4 << (w >> 30)
            if size > 16:
                raise Fault("ldr literal 0x%08x" % w)
            self.vr[w & 31] = self.m.read(pc + 4 * sx(w >> 5, 19), size)
            return
        raise Fault("an instruction the emulator does not know: 0x%08x" % w)

    # --- the SIMD&FP registers: loads, stores and the scalar floating point instructions ---------------------------
    def fp_load_store(self, w):
        """ldr/str (also ldur/stur, pre/post index, register offset) of b, h, s, d and q registers"""
        opc = (w >> 22) & 3
        lg = w >> 30
        if opc >= 2:
            if lg:
                raise Fault("load/store 0x%08x" % w)
            lg = 4
        size = 1 << lg
        rn = (w >> 5) & 31
        base = self.get(rn, sp=True)
        write_back = None
        if (w & 0x3B000000) == 0x39000000:              # unsigned offset
            a = base + size * ((w >> 10) & 0xFFF)
        elif (w >> 21) & 1:                             # register offset
            if (w >> 10) & 3 != 2:
                raise Fault("load/store 0x%08x" % w)
            opt = (w >> 13) & 7
            off = self.get((w >> 16) & 31)
            if opt == 2:
                off &= M32
            elif opt == 6:
                off = sx(off, 32)
            if (w >> 12) & 1:
                off <<= lg
            a = base + off
        else:
            imm = sx(w >> 12, 9)
            mode = (w >> 10) & 3
            if mode == 1:                               # post
                a, write_back = base, base + imm
            elif mode == 3:                             # pre
                a = write_back = base + imm
            elif mode == 0:
                a = base + imm
            else:
                raise Fault("load/store 0x%08x" % w)
        a &= M64
        if opc & 1:
            self.vr[w & 31] = self.m.read(a, size)
        else:
            self.m.write(a, size, self.vr[w & 31])
        if write_back is not None:
            self.set(rn, write_back, 1, sp=True)

    def fp_pair(self, w):
        """ldp/stp of s, d and q registers"""
        lg = 2 + (w >> 30)
        if lg > 4:
            raise Fault("ldp/stp 0x%08x" % w)
        size = 1 << lg
        rn = (w >> 5) & 31
        mode = (w >> 23) & 3
        if mode == 0:
            raise Fault("ldnp/stnp 0x%08x" % w)
        off = size * sx(w >> 15, 7)
        base = self.get(rn, sp=True)
        a = (base + off if mode in (2, 3) else base) & M64
        rt, rt2 = w & 31, (w >> 10) & 31
        if (w >> 22) & 1:
            v1, v2 = self.m.read(a, size), self.m.read(a + size, size)
            self.vr[rt], self.vr[rt2] = v1, v2
        else:
            self.m.write(a, size, self.vr[rt])
            self.m.write(a + size, size, self.vr[rt2])
        if mode in (1, 3):
            self.set(rn, base + off, 1, sp=True)

    def fp(self, w):
        """the scalar floating point data processing instructions of single (type 0) and double (type 1)"""
        typ = (w >> 22) & 3
        if typ > 1 or (w >> 29) & 1:
            raise Fault("floating point 0x%08x" % w)
        F, mask = (FD, M64) if typ else (FS, M32)
        rm = (self.fpcr >> 22) & 3
        vr = self.vr
        rd, rn, rmr = w & 31, (w >> 5) & 31, (w >> 16) & 31
        if (w >> 24) & 1:                               # fmadd, fmsub, fnmadd, fnmsub
            if w >> 31:
                raise Fault("floating point 0x%08x" % w)
            sbit = 1 << (F[0] + F[1])
            a, n, m = vr[(w >> 10) & 31] & mask, vr[rn] & mask, vr[rmr] & mask
            if (w >> 21) & 1:
                a ^= sbit
            if ((w >> 21) ^ (w >> 15)) & 1:
                n ^= sbit
            vr[rd] = fp_muladd(a, n, m, F, rm)
            return
        if not (w >> 21) & 1 or ((w >> 31) and (w & 0xFC00)):
            raise Fault("floating point 0x%08x" % w)
        k = (w >> 10) & 3
        if k == 2:                                      # 2 sources
            if w >> 31:
                raise Fault("floating point 0x%08x" % w)
            o = (w >> 12) & 15
            a, b = vr[rn] & mask, vr[rmr] & mask
            if o == 0:
                r = fp_mul(a, b, F, rm)
            elif o == 1:
                r = fp_div(a, b, F, rm)
            elif o in (2, 3):
                r = fp_add(a, b, F, rm, o == 3)
            elif o <= 7:
                r = fp_minmax(a, b, F, not o & 1, o >= 6)
            elif o == 8:
                r = fp_mul(a, b, F, rm) ^ (1 << (F[0] + F[1]))
            else:
                raise Fault("floating point 0x%08x" % w)
            vr[rd] = r
            return
        if k == 1:                                      # fccmp, fccmpe
            if w >> 31:
                raise Fault("floating point 0x%08x" % w)
            if self.cond((w >> 12) & 15):
                f = fp_compare(vr[rn] & mask, vr[rmr] & mask, F)
            else:
                f = w & 15
            self.n, self.z, self.c, self.v = f >> 3, (f >> 2) & 1, (f >> 1) & 1, f & 1
            return
        if k == 3:                                      # fcsel
            if w >> 31:
                raise Fault("floating point 0x%08x" % w)
            vr[rd] = vr[rn if self.cond((w >> 12) & 15) else rmr] & mask
            return
        if (w >> 12) & 1:                               # fmov #imm
            if w >> 31 or (w >> 5) & 31:
                raise Fault("floating point 0x%08x" % w)
            vr[rd] = fp_expand_imm((w >> 13) & 255, F)
            return
        if (w >> 13) & 1:                               # fcmp, fcmpe
            if w >> 31 or (w >> 14) & 3:
                raise Fault("floating point 0x%08x" % w)
            f = fp_compare(vr[rn] & mask, 0 if (w >> 3) & 1 else vr[rmr] & mask, F)
            self.n, self.z, self.c, self.v = f >> 3, (f >> 2) & 1, (f >> 1) & 1, f & 1
            return
        if (w >> 14) & 1:                               # 1 source
            if w >> 31:
                raise Fault("floating point 0x%08x" % w)
            o = (w >> 15) & 63
            a = vr[rn] & mask
            if o == 0:
                r = a
            elif o == 1:
                r = a & ~(1 << (F[0] + F[1]))
            elif o == 2:
                r = a ^ (1 << (F[0] + F[1]))
            elif o == 3:
                r = fp_sqrt(a, F, rm)
            elif o in (4, 5) and o - 4 != typ:
                r = fp_convert(a, F, FD if o == 5 else FS, rm)
            elif 8 <= o <= 15 and o != 13:
                r = fp_rint(a, F, (RNE, RP, RM, RZ, RNA, None, rm, rm)[o - 8])
            else:
                raise Fault("floating point 0x%08x" % w)
            vr[rd] = r
            return
        # conversions between floating point and integer
        sf = w >> 31
        o = (w >> 16) & 7
        mode = (w >> 19) & 3
        if o == 6 or o == 7:                            # fmov w/x <-> s/d
            if mode or sf != typ:
                raise Fault("floating point 0x%08x" % w)
            if o == 6:
                self.set(rd, vr[rn] & mask, sf)
            else:
                vr[rd] = self.get(rn) & mask
            return
        if o in (2, 3):                                 # scvtf, ucvtf
            if mode:
                raise Fault("floating point 0x%08x" % w)
            v = self.get(rn) & (M64 if sf else M32)
            if o == 2:
                v = sx(v, 64 if sf else 32)
            vr[rd] = fp_from_int(v, F, rm)
            return
        if o in (0, 1) or (o in (4, 5) and mode == 0):  # fcvtns/ps/ms/zs, fcvtas and the unsigned ones
            r = RNA if o >= 4 else (RNE, RP, RM, RZ)[mode]
            self.set(rd, fp_to_int(vr[rn] & mask, F, r, 64 if sf else 32, o & 1), sf)
            return
        raise Fault("floating point 0x%08x" % w)


def load(path, mem):
    """the sections of the exe into memory; the imports: [(dll, name)], their slots get API + 16 i"""
    b = open(path, "rb").read()
    pe = struct.unpack_from("<I", b, 0x3C)[0]
    if b[pe:pe + 4] != b"PE\0\0" or struct.unpack_from("<H", b, pe + 4)[0] != 0xAA64:
        raise Fault("not an exe for ARM64")
    nsec = struct.unpack_from("<H", b, pe + 6)[0]
    opt = pe + 24
    size_opt = struct.unpack_from("<H", b, pe + 20)[0]
    entry = struct.unpack_from("<I", b, opt + 16)[0]
    image_size = struct.unpack_from("<I", b, opt + 56)[0]
    imp_rva = struct.unpack_from("<I", b, opt + 112 + 8)[0]
    img = mem.add(IMAGE, image_size)[1]
    img[0:0x200] = b[0:0x200]
    for i in range(nsec):
        s = opt + size_opt + 40 * i
        vsize, va, rawsize, rawptr = struct.unpack_from("<IIII", b, s + 8)
        img[va:va + min(rawsize, vsize)] = b[rawptr:rawptr + min(rawsize, vsize)]
    imports = []
    d = imp_rva
    while True:
        ilt, _, _, name, iat = struct.unpack_from("<IIIII", img, d)
        if name == 0:
            break
        dll = bytes(img[name:img.index(0, name)]).decode("latin-1").lower()
        k = 0
        while True:
            e = struct.unpack_from("<Q", img, (ilt or iat) + 8 * k)[0]
            if e == 0:
                break
            fn = bytes(img[e + 2:img.index(0, e + 2)]).decode("latin-1")
            struct.pack_into("<Q", img, iat + 8 * k, API + 16 * len(imports))
            imports.append((dll, fn))
            k += 1
        d += 20
    return IMAGE + entry, imports


LIBM = ("sqrt", "floor", "ceil", "fabs", "pow", "sin", "cos", "exp", "log", "fmod", "tan", "asin", "acos", "atan",
        "atan2", "sinh", "cosh", "tanh", "log10", "_hypot", "hypot", "ldexp", "frexp", "modf")

_STRTOD = re.compile(rb"[ \t\n\v\f\r]*([+-]?)"
                     rb"(?:(0x(?:[0-9a-f]+\.?[0-9a-f]*|\.[0-9a-f]+)(?:p[+-]?[0-9]+)?)"
                     rb"|((?:[0-9]+\.?[0-9]*|\.[0-9]+)(?:e[+-]?[0-9]+)?)"
                     rb"|(infinity|inf)|(nan(?:\([0-9a-z_]*\))?))", re.I)


def c_strtod(text):
    """strtod: (the bits of the double, the number of bytes it used); nothing of a number: (0, 0); nan(n) keeps n in
    its fraction as glibc does"""
    mt = _STRTOD.match(text)
    if not mt:
        return 0, 0
    sign = (mt.group(1) == b"-") << 63
    if mt.group(2):
        h = mt.group(2).decode()
        f = float.fromhex(h if "p" in h.lower() else h + "p0")
    elif mt.group(3):
        f = float(mt.group(3))
    elif mt.group(4):
        f = math.inf
    else:
        payload = 0
        try:
            payload = int(mt.group(5)[4:-1] or b"0", 0) if len(mt.group(5)) > 3 else 0
        except ValueError:
            pass
        return sign | 0x7FF8000000000000 | (payload & ((1 << 51) - 1)), mt.end()
    return sign | double_to_bits(f), mt.end()


def format_hex_double(b, prec, upper, flags):
    """%a: 0x1.8p+1; a subnormal as 0x0.xxxp-1022 (as glibc does), the digits rounded to even with a precision"""
    sign = b >> 63
    ex = (b >> 52) & 0x7FF
    frac = b & ((1 << 52) - 1)
    lead = 1
    if ex == 0:
        lead = 0
        e = -1022 if frac else 0
    else:
        e = ex - 1023
    if prec is not None and prec < 13:
        cut = 4 * (13 - prec)
        mant = (lead << 52) | frac
        q = mant >> cut
        q += _round_up(q, mant & ((1 << cut) - 1), 1 << (cut - 1), 0, RNE)
        lead, frac = q >> (4 * prec), q & ((1 << (4 * prec)) - 1)
        digits = ("%0*x" % (prec, frac)) if prec else ""
    else:
        digits = ("%013x" % frac).rstrip("0")
        if prec is not None:
            digits = digits.ljust(prec, "0")
    s = "0x%x" % lead
    if digits or "#" in flags:
        s += "." + digits
    s += "p%+d" % e
    if upper:
        s = s.upper()
    return ("-" if sign else "+" if "+" in flags else " " if " " in flags else "") + s


def format_double(spec, conv, b):
    """one %f/%e/%g/%a of printf: spec is "%" with its flags, width and precision"""
    mt = re.match(r"%([-+ 0#]*)(\d*)(?:\.(\d*))?$", spec)
    flags, width = mt.group(1), int(mt.group(2) or 0)
    prec = None if mt.group(3) is None else int(mt.group(3) or 0)
    f = bits_to_double(b)
    if math.isinf(f) or math.isnan(f):                  # inf, nan: no zeros in front (as C), -nan with its sign
        s = ("-" if b >> 63 else "+" if "+" in flags else " " if " " in flags else "")
        s += ("inf" if math.isinf(f) else "nan")
        if conv in "FEGA":
            s = s.upper()
        return s.ljust(width) if "-" in flags else s.rjust(width)
    if conv in "aA":
        s = format_hex_double(b, prec, conv == "A", flags)
        if len(s) < width:
            if "-" in flags:
                s = s.ljust(width)
            elif "0" in flags:
                k = 3 if s[0] in "+- " else 2
                s = s[:k] + "0" * (width - len(s)) + s[k:]
            else:
                s = s.rjust(width)
        return s
    return (spec + conv) % f


class Windows:
    """the functions of the DLLs"""

    def __init__(self, cpu, mem, cmdline, out):
        self.cpu, self.m, self.out = cpu, mem, out
        self.heap = mem.add(HEAP, 0x100000)
        self.heap_used = 16
        self.blocks = {}
        self.files = {}
        self.next_handle = 0x100
        mem.add(CMDLINE, 0x10000)
        mem.put(CMDLINE, cmdline + b"\0")

    def arg(self, i):
        if i < 8:
            return self.cpu.x[i]
        return self.m.read(self.cpu.sp + 8 * (i - 8), 8)

    def alloc(self, n):
        n = (n + 15) & ~15
        while self.heap_used + n > len(self.heap[1]):
            self.heap[1].extend(bytearray(len(self.heap[1])))
        a = HEAP + self.heap_used
        self.heap_used += n
        self.blocks[a] = n
        return a

    def format(self, fmt, first):
        """printf: %d %i %u %x %X %c %s %f %F %e %E %g %G %a %A %% with flags, width and precision (also *); ll: 64
        bits (%lld); a double behind ... comes as 64 bits in x1..x7 and on the stack, as an integer does on Windows"""
        out = bytearray()
        i, k = 0, first
        while i < len(fmt):
            c = fmt[i]
            if c != 37 or i + 1 >= len(fmt):
                out.append(c)
                i += 1
                continue
            j = i + 1
            while j < len(fmt) and fmt[j] in b"-+ 0#.0123456789l*":
                j += 1
            wide = b"ll" in fmt[i:j]                    # %lld, %llu, %llx: 64 bits
            spec = fmt[i:j].replace(b"l", b"").decode("latin-1")
            while "*" in spec:                          # %*d, %.*f: the width or precision from the next int
                spec = spec.replace("*", str(sx(self.arg(k), 32)), 1)
                k += 1
            conv = chr(fmt[j]) if j < len(fmt) else "%"
            i = j + 1
            if conv == "%":
                out.append(37)
                continue
            v = self.arg(k)
            k += 1
            bits, mask = (64, M64) if wide else (32, M32)
            if conv in "di":
                out += ((spec + "d") % sx(v, bits)).encode("latin-1")
            elif conv == "u":
                out += ((spec + "d") % (v & mask)).encode("latin-1")
            elif conv in "xX":
                out += ((spec + conv) % (v & mask)).encode("latin-1")
            elif conv == "c":
                out += ((spec + "s") % chr(v & 255)).encode("latin-1")
            elif conv == "s":
                out += ((spec + "s") % self.m.text(v & M64).decode("latin-1")).encode("latin-1")
            elif conv in "fFeEgGaA":
                out += format_double(spec, conv, v & M64).encode("latin-1")
            else:
                raise Fault("printf: %%%s" % conv)
        return bytes(out)

    def libm(self, name):
        """msvcrt's functions of <math.h>: doubles in d0, d1 (ldexp: the int in w0; frexp, modf: the pointer in x0),
        the result in d0"""
        vr = self.cpu.vr
        a, b = vr[0] & M64, vr[1] & M64
        if name == "ldexp":
            r = double_to_bits(math.ldexp(bits_to_double(a), sx(self.cpu.x[0] & 0xFFFFFFFF, 32)))
        elif name == "frexp":
            f, e = math.frexp(bits_to_double(a))
            self.m.write(self.cpu.x[0], 4, e)
            r = double_to_bits(f) if math.isfinite(bits_to_double(a)) else a
        elif name == "modf":
            x = bits_to_double(a)
            if math.isinf(x):
                self.m.write(self.cpu.x[0], 8, a)
                r = double_to_bits(math.copysign(0.0, x))
            else:
                f, i = math.modf(x)
                self.m.write(self.cpu.x[0], 8, double_to_bits(i))
                r = double_to_bits(f)
        elif name == "sqrt":
            r = fp_sqrt(a, FD, RNE)
        elif name == "floor":
            r = fp_rint(a, FD, RM)
        elif name == "ceil":
            r = fp_rint(a, FD, RP)
        elif name == "fabs":
            r = a & (M64 >> 1)
        else:
            x, y = bits_to_double(a), bits_to_double(b)
            try:
                if name == "pow":
                    if x == 0 and y < 0:
                        odd = y == int(y) and int(y) & 1
                        f = math.copysign(math.inf, x) if odd else math.inf
                    else:
                        f = math.pow(x, y)
                elif name == "fmod":
                    f = math.fmod(x, y)
                elif name == "atan2":
                    f = math.atan2(x, y)
                elif name in ("hypot", "_hypot"):
                    f = math.hypot(x, y)
                elif name == "log":
                    f = -math.inf if x == 0 else math.log(x)
                else:
                    f = getattr(math, name)(x)
            except OverflowError:
                f = math.inf
                if name == "pow" and x < 0 and y == int(y) and int(y) & 1:
                    f = -math.inf
            except ValueError:
                f = math.nan
            r = double_to_bits(f)
        vr[0] = r
        return self.cpu.x[0]

    def write_out(self, bs):
        self.out.write(bs)

    def call(self, dll, name):
        x, m = self.cpu.x, self.m
        h32 = lambda v: v & M32                                     # noqa: E731
        if name == "ExitProcess":
            raise Ended(sx(x[0], 32))
        if name == "GetStdHandle":
            return h32(x[0])
        if name == "GetCommandLineA":
            return CMDLINE
        if name == "GetEnvironmentVariableA":                       # 0 for a name not set, as Windows
            value = os.environ.get(m.text(x[0]).decode("latin-1"))
            if value is None:
                return 0
            data = value.encode("latin-1", "replace")
            if len(data) + 1 > h32(x[2]):
                return len(data) + 1
            m.put(x[1], data + b"\0")
            return len(data)
        if name == "GetProcessHeap":
            return 1
        if name == "HeapAlloc":
            return self.alloc(h32(x[2]))
        if name == "HeapReAlloc":
            old, n = x[2] & M64, h32(x[3])
            a = self.alloc(n)
            keep = min(self.blocks.get(old, 0), n)
            m.put(a, m.bytes_at(old, keep))
            return a
        if name == "HeapFree":
            return 1
        if name == "malloc":                                        # msvcrt.dll (lib\windows\malloc.c)
            return self.alloc(h32(x[0]))
        if name == "calloc":
            n = h32(x[0]) * h32(x[1])
            a = self.alloc(n)
            m.put(a, bytes(n))
            return a
        if name == "realloc":
            old, n = x[0] & M64, h32(x[1])
            a = self.alloc(n)
            if old:
                m.put(a, m.bytes_at(old, min(self.blocks.get(old, 0), n)))
            return a
        if name == "free":
            return 0
        if name in ("GetTickCount", "timeGetTime"):
            return (1000000 + self.cpu.steps // 1000) & M32         # as Windows: not 0 at the start
        if name in ("timeBeginPeriod", "timeEndPeriod"):
            return 0
        if name == "WriteFile":
            h, data = h32(x[0]), m.bytes_at(x[1], h32(x[2])) if h32(x[2]) else b""
            if h == 0xFFFFFFF5:
                self.write_out(data)
            elif h == 0xFFFFFFF4:                                   # the error output: stderr, as on Windows
                sys.stderr.buffer.write(data)
                sys.stderr.flush()
            elif h in self.files:
                self.files[h].write(data)
            else:
                return 0
            if x[3]:
                m.write(x[3], 4, len(data))
            return 1
        if name == "ReadFile":
            h, n = h32(x[0]), h32(x[2])
            if h == 0xFFFFFFF6:
                data = sys.stdin.buffer.read(n) if n else b""
            elif h in self.files:
                data = self.files[h].read(n)
            else:
                return 0
            m.put(x[1], data)
            if x[3]:
                m.write(x[3], 4, len(data))
            return 1
        if name == "CreateFileA":
            fname = m.text(x[0]).decode("latin-1")
            write = bool(h32(x[1]) & 0x40000000)
            disp = h32(x[4])
            exists = os.path.isfile(fname)
            if (disp in (3, 5) and not exists) or (disp == 1 and exists):
                return M64
            if disp in (1, 2, 5) or (disp == 4 and not exists):
                f = open(fname, "w+b")
            else:
                f = open(fname, "r+b" if write else "rb")
            h = self.next_handle
            self.next_handle += 4
            self.files[h] = f
            return h
        if name == "CloseHandle":
            f = self.files.pop(h32(x[0]), None)
            if f and f not in self.files.values():              # a handle of DuplicateHandle keeps it open
                f.close()
            return 1
        if name == "GetCurrentProcess":
            return M64
        if name == "DuplicateHandle":                               # the same file, the same place in it
            f = self.files.get(h32(x[1]))
            if not f:
                return 0
            h = self.next_handle
            self.next_handle += 4
            self.files[h] = f
            m.write(x[3], 8, h)
            return 1
        if name == "GetCurrentDirectoryA":
            d = os.getcwd().encode("latin-1")
            if len(d) + 1 > h32(x[0]):
                return len(d) + 1
            m.put(x[1], d + b"\0")
            return len(d)
        if name == "GetSystemTimeAsFileTime":                     # 100 ns since 1601
            m.write(x[0], 8, int(time.time() * 10000000) + 116444736000000000)
            return 0
        if name == "GetFileSize":
            f = self.files.get(h32(x[0]))
            if not f:
                return M32
            f.flush()
            return os.fstat(f.fileno()).st_size
        if name == "SetFilePointer":
            f = self.files.get(h32(x[0]))
            if not f:
                return M32
            f.seek(sx(x[1], 32), h32(x[3]))
            return f.tell()
        if name == "DeleteFileA":
            try:
                os.remove(m.text(x[0]).decode("latin-1"))
            except OSError:
                return 0
            return 1
        if name == "MoveFileExA":                                   # flags 1: one there before is replaced
            old, new = m.text(x[0]).decode("latin-1"), m.text(x[1]).decode("latin-1")
            try:
                if h32(x[2]) & 1:
                    os.replace(old, new)
                else:
                    os.rename(old, new)
            except OSError:
                return 0
            return 1
        if name == "printf":
            s = self.format(m.text(x[0]), 1)
            self.write_out(s)
            return len(s)
        if name == "sprintf":
            s = self.format(m.text(x[1]), 2)
            m.put(x[0], s + b"\0")
            return len(s)
        if name in LIBM:
            return self.libm(name)
        if name in ("strtod", "atof"):
            text = m.text(x[0])
            f, used = c_strtod(text)
            if name == "strtod" and x[1]:
                m.write(x[1], 8, x[0] + used)
            self.cpu.vr[0] = f
            return x[0]
        if name == "strlen":
            return len(m.text(x[0]))
        if name == "fflush":
            self.out.flush()
            return 0
        if name == "CharUpperA":
            s = m.text(x[0])
            m.put(x[0], s.upper())
            return x[0]
        raise Fault("%s!%s is not in the emulator" % (dll, name))


def run(path, args=(), steps=2000000000, out=None):
    """the program until it ends: its exit code"""
    out = out or sys.stdout.buffer
    mem = Memory()
    entry, imports = load(path, mem)
    mem.add(STACK_LOW, STACK_TOP - STACK_LOW)
    mem.add(API, 16 * (len(imports) + 1))
    cpu = Cpu(mem)
    cmdline = b'"' + os.path.basename(path).encode("latin-1") + b'"'
    for a in args:
        cmdline += b" " + a.encode("latin-1")
    win = Windows(cpu, mem, cmdline, out)
    cpu.sp = STACK_TOP
    cpu.pc = entry
    cpu.x[30] = API + 16 * len(imports)                 # the entry returns: the end with w0
    end = API + 16 * len(imports)
    try:
        while cpu.steps < steps:
            if cpu.pc >= API:
                if cpu.pc == end:
                    raise Ended(sx(cpu.x[0], 32))
                dll, name = imports[(cpu.pc - API) // 16]
                r = win.call(dll, name)
                cpu.x[0] = r & M64
                cpu.pc = cpu.x[30]
                continue
            cpu.step()
        raise Fault("more than %d steps" % steps)
    except Ended as e:
        out.flush()
        return e.code
    finally:
        for f in win.files.values():
            f.close()


def main():
    argv = sys.argv[1:]
    steps = 2000000000
    if "--steps" in argv:
        i = argv.index("--steps")
        steps = int(argv[i + 1])
        del argv[i:i + 2]
    if not argv:
        print(__doc__)
        sys.exit(2)
    try:
        code = run(argv[0], argv[1:], steps)
    except Fault as e:
        sys.stdout.flush()
        sys.stderr.write("a64_emu: %s\n" % e)
        sys.exit(99)
    sys.exit(code)


if __name__ == "__main__":
    main()
