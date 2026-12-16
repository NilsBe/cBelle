"""Literals for the test of fpconv.c (decimal and hex floating literals into the bits of a double and a float).

    python tests/fpconv_gen.py [count] [seed] > literals.txt

Writes one literal per line: edge cases, powers of ten, exact halfway points between neighbouring doubles and floats
(and just above and below them, also with hundreds of digits), random decimals of many lengths and exponents, and hex
floats. The comparison is done by fpconv_check.py (fpconv_test.c translated by cbelle against strtod/strtof of glibc).
"""
import random
import struct
import sys
from fractions import Fraction


def dec_exact(fr):
    """The exact decimal of a fraction whose denominator is a power of 2, as DIGITSe-K (or an integer)."""
    n, d = fr.numerator, fr.denominator
    k = d.bit_length() - 1
    assert d == 1 << k
    return "%de-%d" % (n * 5 ** k, k) if k else str(n)


def neighbours_mid(bits, fmt, nbits):
    """The value of the float with bits and the midpoint to the next one up, as fractions."""
    a = Fraction(struct.unpack(fmt, struct.pack(fmt[0] + ("Q" if nbits == 64 else "I"), bits))[0])
    b = Fraction(struct.unpack(fmt, struct.pack(fmt[0] + ("Q" if nbits == 64 else "I"), bits + 1))[0])
    return a, (a + b) / 2


def around(lines, fr):
    """The exact decimal of fr and decimals just above and below it."""
    s = dec_exact(fr)
    lines.append(s)
    if "e-" in s:
        digits, k = s.split("e-")
        k = int(k)
    else:
        digits, k = s, 0
    if len(digits) < 600 and int(digits) % 4 == 1:
        # the digit that decides far behind the kept digits (cbelle keeps 800): above, below, exactly
        for zeros in (790, 805, 1200):
            lines.append("%s%s1e-%d" % (digits, "0" * zeros, k + zeros + 1))
            lines.append("%s%se-%d" % (int(digits) - 1, "9" * zeros, k + zeros))
        lines.append("%s%se-%d" % (digits, "0" * 1500, k + 1500))
    for extra in (1, 3, 20):
        lines.append("%s%s1e-%d" % (digits, "0" * (extra - 1), k + extra))      # a little above
        lines.append("%se-%d" % (str(int(digits) * 10 ** extra - 1), k + extra))  # a little below


def random_decimal(rng, lo, hi):
    ndig = rng.choice([1, 2, 3, 5, 8, 12, 15, 16, 17, 18, 19, 20, 25, 30, 40, 60, rng.randint(1, 120)])
    digits = "".join(rng.choice("0123456789") for _ in range(ndig))
    if rng.random() < 0.2:
        digits = "0" * rng.randint(1, 5) + digits
    exp = rng.randint(lo, hi) - ndig
    pos = rng.randint(0, len(digits))
    form = rng.randint(0, 5)
    if form == 0:
        s = digits
    else:
        s = digits[:pos] + "." + digits[pos:]
        exp += len(digits) - pos
    if form != 0 or rng.random() < 0.7:
        e = rng.choice("eE")
        sign = rng.choice(["", "+", "-"]) if exp >= 0 else "-"
        if exp == 0 and sign == "-":
            sign = ""
        if rng.random() < 0.1:
            s += "%s%s%0*d" % (e, sign, rng.randint(1, 4), abs(exp))
        else:
            s += "%s%s%d" % (e, sign, abs(exp))
    return s


def random_hex(rng):
    ndig = rng.choice([1, 2, 4, 6, 7, 8, 13, 14, 15, 16, 20, 30, 40])
    digits = "".join(rng.choice("0123456789abcdefABCDEF") for _ in range(ndig))
    pos = rng.randint(0, ndig)
    m = digits[:pos] + ("." if rng.random() < 0.7 else "") + digits[pos:]
    if m == ".":
        m = "1."
    exp = rng.randint(-1200, 1100) if rng.random() < 0.7 else rng.randint(-170, 140)
    return rng.choice(["0x", "0X"]) + m + rng.choice("pP") + ("%+d" % exp if rng.random() < 0.5 else str(exp))


def main():
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 12000
    rng = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
    lines = []
    # edge cases
    lines += ["0", "0.0", "0.", ".0", "0e0", "0e999999", "000.000e-5", "0x0p0", "0x.0p99999", "1", "1.", ".5", "1e10",
              "2.5E-3", "1e+308", "0x1.8p3", "0X.Cp-2", "0.1", "0.3", "0.2", "9007199254740993", "9007199254740992",
              "9007199254740995", "2.2250738585072011e-308", "2.2250738585072012e-308", "2.2250738585072014e-308",
              "1.7976931348623157e308", "1.7976931348623158e308", "1.7976931348623159e308", "1.797693134862315807e308",
              "1.7976931348623157e309", "4.9e-324", "5e-324", "2.4703282292062327e-324", "2.4703282292062328e-324",
              "3e-324", "1e-324", "2e-324", "1e-400", "1e99999", "1e-99999", "1e999999999999", "1e-999999999999",
              "3.4028235e38", "3.4028234663852886e38", "3.4028235677973366e38", "3.4028235677973367e38", "3.5e38",
              "1.17549435e-38", "1.1754942e-38", "1.4e-45", "1.401298464324817e-45", "7.006492321624085e-46",
              "7.0064923216240854e-46", "7e-46", "16777217", "16777216", "16777219", "33554435", "1e23", "8.5e-1",
              "123456789012345678901234567890", "0.000000000000000000000000000000000000000000001",
              "100000000000000000000000000000000000000000000000000000000000000000", "4503599627370496.5",
              "4503599627370497.5", "0x1p-1074", "0x1p-1075", "0x1.0000000000001p-1075", "0x1p-1076", "0x1p1023",
              "0x1.fffffffffffffp1023", "0x1.fffffffffffff8p1023", "0x1.fffffffffffff7ffp1023", "0x1p1024",
              "0x1.fffffep127", "0x1.ffffffp127", "0x1p-149", "0x1p-150", "0x1.000002p-150", "0x1p-126",
              "0x.000000000000000000000000000000000000000001p0", "0x1000000000000000000000000000000000000000001p-160",
              "0x1.000000000000080000000000000000000000000001p0", "0x1.0000000000000800000000000000p0",
              "0x1.0000000000001800000000000000p0", "0x1.000001p0", "0x1.000003p0", "0x1.0000010000000000000001p0"]
    # powers of ten and their neighbours
    for k in range(-360, 330):
        lines.append("1e%d" % k)
        lines.append("9.9999999999999999999e%d" % k)
        if -60 < k < 60:
            lines.append(("0." + "0" * (-k - 1) + "1") if k < 0 else "1" + "0" * k)
    # halfway points of doubles: low subnormals, high subnormals, normal numbers, the top
    picks = list(range(0, 40)) + [(1 << 52) - k for k in range(1, 20)] + [(1 << 52) + k for k in range(0, 10)]
    picks += [0x7FEFFFFFFFFFFFFF - k for k in range(1, 11)]
    picks += [rng.getrandbits(63) % 0x7FEFFFFFFFFFFFFF for _ in range(250)]
    for b in picks:
        a, mid = neighbours_mid(b, "<d", 64)
        around(lines, mid)
        if a:
            lines.append(dec_exact(a))
    # the midpoint above DBL_MAX (rounds to infinity) and just below it
    dmax = Fraction(struct.unpack("<d", struct.pack("<Q", 0x7FEFFFFFFFFFFFFF))[0])
    around(lines, dmax + Fraction(2) ** (1023 - 53))
    # halfway points of floats
    picks = list(range(0, 40)) + [(1 << 23) - k for k in range(1, 20)] + [(1 << 23) + k for k in range(0, 10)]
    picks += [0x7F7FFFFF - k for k in range(1, 11)]
    picks += [rng.getrandbits(31) % 0x7F7FFFFF for _ in range(400)]
    for b in picks:
        a, mid = neighbours_mid(b, "<f", 32)
        around(lines, mid)
    fmax = Fraction(struct.unpack("<f", struct.pack("<I", 0x7F7FFFFF))[0])
    around(lines, fmax + Fraction(2) ** (127 - 24))
    # long strings: leading zeros, many digits, trailing zeros
    lines.append("0" * 300 + "1.5")
    lines.append("0." + "0" * 400 + "1e400")
    lines.append("1" + "0" * 400 + "e-400")
    for zeros in (798, 799, 800, 801, 900, 2500):
        lines.append("1." + "0" * zeros + "1")
        lines.append("1" + "0" * zeros + "1e-%d" % (zeros + 1))
        lines.append("0x1." + "0" * zeros + "1p0")
        lines.append("9." + "9" * zeros)
    lines.append("2" * 1000 + "e-1000")
    lines.append("9" * 1100 + "e-1100")
    lines.append("1" * 1500 + "e-1800")
    lines.append("7" * 2000 + "e-2300")
    # random hex floats
    for _ in range(count // 8):
        lines.append(random_hex(rng))
    # random decimals over the range of doubles and of floats
    while len(lines) < count + 8000:
        if rng.random() < 0.5:
            lines.append(random_decimal(rng, -345, 320))
        else:
            lines.append(random_decimal(rng, -50, 45))
    sys.stdout.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
