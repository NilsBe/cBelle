"""The floating conversions of lib/printf.c (%f %e %g %a) and fp_strtod_bits / fp_strtof_bits of lib/strtod.c against
glibc: builds tests/float_driver.c with gcc in WSL (the reference) and with cbelle for the targets named, feeds both
the same random and chosen cases and compares every line.

    python tests/float_compare.py [--count N] [--seed S] [--targets windows-x86,windows-x64,linux-x64,linux-x86,
                                   windows-arm64] [--keep DIR] [--sample N] [--only PSF]

Run from the folder cBelle. windows-arm64 runs in tools/a64_emu.py (slow: --sample 2000).
"""
import argparse
import os
import random
import struct
import subprocess
import sys
import tempfile
from fractions import Fraction

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)          # cBelle
REPO = os.path.dirname(ROOT)


def wsl_path(p):
    p = os.path.abspath(p).replace('\\', '/')
    return '/mnt/' + p[0].lower() + p[2:]


def bits_of(x):
    return struct.unpack('<Q', struct.pack('<d', x))[0]


def dbl_of(b):
    return struct.unpack('<d', struct.pack('<Q', b))[0]


def next_up(b):
    return b + 1


def rand_bits(r):
    k = r.random()
    if k < 0.5:
        return r.getrandbits(64)
    if k < 0.7:                       # around 1: exponents 1023 +- 70
        e = 1023 + r.randint(-70, 70)
        return (r.getrandbits(1) << 63) | (e << 52) | r.getrandbits(52)
    if k < 0.8:                       # subnormal
        return (r.getrandbits(1) << 63) | r.getrandbits(r.randint(1, 52))
    if k < 0.9:                       # few bits in the mantissa (short decimals, ties)
        e = r.randint(0, 2046)
        return (r.getrandbits(1) << 63) | (e << 52) | (r.getrandbits(8) << 44)
    e = r.choice([0, 1, 2, 2045, 2046, 1022, 1023, 1024])
    return (r.getrandbits(1) << 63) | (e << 52) | r.getrandbits(52)


SPECIAL = [0, 1 << 63, 0x7ff0000000000000, 0xfff0000000000000, 0x7ff8000000000000, 0xfff8000000000000,
           0x7ff0000000000001, 0x7ff4000000000000, 1, 0x000fffffffffffff, 0x0010000000000000, 0x7fefffffffffffff,
           0x8000000000000001, 0x3ff0000000000000, 0xbff0000000000000, 0x3fe0000000000000, 0x4004000000000000,
           0x3ff8000000000000, 0x3fc0000000000000, bits_of(1e22), bits_of(1e23), bits_of(0.1), bits_of(0.125),
           bits_of(2.5), bits_of(0.5), bits_of(1.5), bits_of(9.5), bits_of(0.05), bits_of(0.15), bits_of(0.25),
           bits_of(1e300), bits_of(1e-300), bits_of(123456789.0), bits_of(0.0001), bits_of(0.00001),
           bits_of(99999.95), bits_of(999999.5), bits_of(9.9999995e-5), bits_of(100000.0), bits_of(999999.0),
           bits_of(1000000.0), bits_of(0.000099999), bits_of(9.5), bits_of(99.5), bits_of(0.95), bits_of(1e15),
           bits_of(1e16), bits_of(1e17), bits_of(4503599627370496.5), bits_of(2.0 ** 52 + 1), bits_of(2.0 ** 53),
           bits_of(1.7976931348623157e308), bits_of(2.2250738585072014e-308), bits_of(3.0), bits_of(1 / 3.0)]

CONVS = 'fFeEgGaA'


def rand_format(r, conv=None):
    if conv is None:
        conv = r.choice(CONVS)
    flags = ''.join(f for f in '-+ #0' if r.random() < 0.25)
    if r.random() < 0.3:
        flags = ''.join(r.sample(flags, len(flags)))
    width = '' if r.random() < 0.5 else str(r.randint(1, 40))
    k = r.random()
    if k < 0.25:
        prec = ''
    elif k < 0.85:
        prec = '.' + str(r.randint(0, 30))
    elif k < 0.97:
        prec = '.' + str(r.randint(30, 80))
    else:
        prec = '.' + str(r.randint(80, 1100))
    if r.random() < 0.03:
        prec = '.'
    size = 'l' if r.random() < 0.05 else ''
    return '%' + flags + width + prec + size + conv


def tie_cases(r):
    """values odd / 2^j: their decimal ends in a 5 at place j, a tie at precision j - 1"""
    out = []
    a = r.randrange(1, 1 << r.randint(1, 52), 2)
    j = r.randint(1, 70)
    x = Fraction(a, 1 << j)
    b = bits_of(float(x))
    if Fraction(dbl_of(b)) != x:
        return out
    if r.random() < 0.5:
        b |= 1 << 63
    out.append('P %x %%.%df' % (b, j - 1))
    n = len(str(a * 5 ** j))          # the significant digits of the exact decimal
    out.append('P %x %%.%de' % (b, max(n - 2, 0)))
    out.append('P %x %%.%dg' % (b, max(n - 1, 1)))
    out.append('P %x %%#.%dg' % (b, max(n - 1, 1)))
    return out


def printf_cases(r, count):
    cases = []
    for b in SPECIAL:
        for conv in CONVS:
            for prec in ['', '.0', '.1', '.2', '.3', '.5', '.10', '.17', '.20', '.40', '.60']:
                cases.append('P %x %%%s%s' % (b, prec, conv))
            for flags in ['-', '+', ' ', '#', '0', '+0', '- ', '#0', '-#', '+ ', '0#+', '-+#0 ']:
                for width in ['', '1', '12', '30']:
                    if r.random() < 0.7:
                        continue
                    cases.append('P %x %%%s%s%s' % (b, flags, width, conv))
                    cases.append('P %x %%%s%s.0%s' % (b, flags, width, conv))
    for b in [bits_of(1e300), bits_of(-1e300), 1, 0x000fffffffffffff, bits_of(1e-300), 0x7fefffffffffffff]:
        for conv in 'fe':
            for p in [60, 100, 400, 800, 1074, 1100, 1500]:
                cases.append('P %x %%.%d%s' % (b, p, conv))
    for _ in range(count // 10):
        cases.extend(tie_cases(r))
    for _ in range(count // 20):     # %g around its switches and at its rounding
        e = r.randint(-7, 20)
        p = r.randint(0, 17)
        m = r.choice(['9' * r.randint(1, 18), '95', '9995', '1', '5', '45', '0.5'])
        try:
            x = float(m + 'e' + str(e))
        except ValueError:
            continue
        b = bits_of(x)
        for d in (-1, 0, 1):
            cases.append('P %x %%.%dg' % (b + d, p))
            cases.append('P %x %%#.%dg' % (b + d, p))
            cases.append('P %x %%.%de' % (b + d, p))
            cases.append('P %x %%.%df' % (b + d, p))
    for _ in range(count // 20):
        b = rand_bits(r)
        w = r.randint(-30, 30)
        p = r.randint(-3, 30)
        conv = r.choice(CONVS)
        flags = ''.join(f for f in '-+ #0' if r.random() < 0.25)
        cases.append('W %x %d %d %%%s*.*%s' % (b, w, p, flags, conv))
    while len(cases) < count:
        cases.append('P %x %s' % (rand_bits(r), rand_format(r)))
    return cases


def decimal_of(x):
    """the exact decimal text of the Fraction x (its denominator a power of 2), plain digits with a point"""
    sign = '-' if x < 0 else ''
    x = abs(x)
    den = x.denominator
    j = den.bit_length() - 1
    assert den == 1 << j
    n = x.numerator * 5 ** j
    s = str(n).rjust(j + 1, '0')
    if j == 0:
        return sign + s
    return sign + s[:-j] + '.' + s[-j:]


def midpoint(b, float32=False):
    """the exact middle between the (positive) double or float of the bits b and the next one"""
    if float32:
        lo = Fraction(struct.unpack('<f', struct.pack('<I', b))[0])
        hi = struct.unpack('<f', struct.pack('<I', b + 1))[0]
    else:
        lo = Fraction(dbl_of(b))
        hi = dbl_of(b + 1)
    if hi == float('inf'):
        hi = lo + (lo - Fraction(dbl_of(b - 1) if not float32 else struct.unpack('<f', struct.pack('<I', b - 1))[0]))
    return (lo + Fraction(hi)) / 2


def sci(text, r):
    """the plain decimal text written with an exponent, the point somewhere else"""
    neg = text.startswith('-')
    if neg:
        text = text[1:]
    if '.' in text:
        ip, fp = text.split('.')
    else:
        ip, fp = text, ''
    digits = (ip + fp).lstrip('0')
    # the value is digits[0].digits[1:] times 10^e
    e = len(ip) - (len(ip + fp) - len(digits)) - 1
    if not digits:
        return ('-' if neg else '') + '0e0'
    shift = r.randint(-3, 3)
    pos = 1 + shift
    if pos <= 0:
        mant = '0.' + '0' * (-pos) + digits
    elif pos >= len(digits):
        mant = digits + '0' * (pos - len(digits))
    else:
        mant = digits[:pos] + '.' + digits[pos:]
    return ('-' if neg else '') + mant + r.choice('eE') + str(e - shift)


def strtod_cases(r, count, letter='S'):
    f32 = letter == 'F'
    cases = []
    fixed = ['0', '-0', '+0', '1', '-1', '0.1', '3.14159', '1e10', '1E-10', '  42', '\t-7.5e3x', '.5', '5.', '.',
             '', '-', '+', 'e5', '1e', '1e+', '1e-', '1e+5', 'inf', 'INF', '-inf', 'Infinity', 'infinit', 'infinityx',
             'nan', 'NaN', '-nan', 'nan()', 'nan(123)', 'nan(0x123)', 'nan(abc)', 'nan(0777)', 'nan(_)', 'nan(1',
             'nan(0x7ffffffffffff)', 'nan(0xfffffffffffff)', 'nan(18446744073709551615)', 'nan(99999999999999999999)',
             'nan(0x)', 'nan(09)', 'nanx', 'na', 'in', '0x', '0x.', '0x.p1', '0xp1', '0x1', '0x1p', '0x1p3', '0X1.8P+1',
             '0x.8p-1', '0x1.fffffffffffff8p1023', '0x1.fffffffffffffp1023', '0x1p1024', '0x1p-1074', '0x1p-1075',
             '0x1.8p-1075', '0x1p-1076', '0x0.0000000000001p-1022', '0x1.0000000000000800000001p0',
             '0x1.00000000000008p0', '0x1.00000000000018p0', '0x123456789abcdef0123p0', '0x0000000000000000001p0',
             '1e309', '1e308', '-1e309', '1.7976931348623157e308', '1.7976931348623158e308', '1.7976931348623159e308',
             '2.2250738585072014e-308', '2.2250738585072011e-308', '2.2250738585072012e-308', '4.9406564584124654e-324',
             '2.4703282292062327e-324', '2.4703282292062328e-324', '2.4703282292062327208828439643411068618252990130716'
             '238221279284125033775364e-324', '1e-324', '3e-324', '1e-400', '1e400', '0e999999', '0.0e-99999',
             '1e999999999999', '1e-999999999999', '00000000000000000000001.5', '0.000000000000000000000000001',
             '9007199254740993', '9007199254740992.5', '9007199254740993.0000000001', '123456789012345678901234567890',
             '1' + '0' * 400 + 'e-400', '0.' + '0' * 400 + '1e400', '1' * 1000, '1.' + '1' * 1000 + 'e-5',
             '0x1.' + '0' * 100 + '1p0', '3.4028235e38', '3.4028236e38', '3.40282356779733661637539395458142568448e38',
             '1.17549435e-38', '1.1754942e-38', '1.401298464324817e-45', '7.006492321624085e-46',
             '7.006492321624086e-46', '1e-46', '0x1p-149', '0x1p-150', '0x1.8p-150', '0x1p128', '0x1.fffffep127',
             '0x1.ffffffp127', '- 1', '+-1', '1.5e+0x', '1..5', '1e5.5', ' \n\v\f\r 8']
    for t in fixed:
        cases.append(letter + ' ' + t)
    while len(cases) < count:
        k = r.random()
        if k < 0.3:                    # the middle between two doubles, exactly or a little beside
            if f32:
                b = r.getrandbits(31)
                if (b >> 23) == 255:
                    continue
            else:
                b = r.getrandbits(63)
                if (b >> 52) == 2047:
                    continue
                if r.random() < 0.3:
                    b = r.choice([r.getrandbits(52), (r.choice([1, 2, 2045, 2046]) << 52) | r.getrandbits(52)])
            m = midpoint(b, f32)
            t = decimal_of(m)
            w = r.random()
            if w < 0.3:
                t = t + '0' * r.randint(0, 5) + '1'
            elif w < 0.5:              # a little below: the last digit one less (it is a 5)
                t = t[:-1] + '4' + '9' * r.randint(0, 30)
            if r.random() < 0.5:
                t = sci(t, r)
            if r.random() < 0.5:
                t = '-' + t
            cases.append(letter + ' ' + t)
        elif k < 0.5:                  # a double printed with 17 digits, or fewer
            if f32:
                b = r.getrandbits(32)
                x = struct.unpack('<f', struct.pack('<I', b))[0]
            else:
                x = dbl_of(r.getrandbits(64))
            if x != x or x in (float('inf'), float('-inf')):
                continue
            cases.append(letter + ' ' + ('%.' + str(r.randint(1, 25)) + r.choice('eEg') + '') % x)
        elif k < 0.75:                 # random digits
            nd = r.choice([r.randint(1, 20), r.randint(1, 40), r.randint(1, 900)])
            ds = ''.join(r.choice('0123456789') for _ in range(nd))
            p = r.randint(0, nd)
            t = ds[:p] + ('.' if r.random() < 0.7 else '') + ds[p:]
            if r.random() < 0.7:
                t += r.choice('eE') + r.choice(['', '+', '-']) + str(r.randint(0, 400))
            if r.random() < 0.3:
                t = r.choice(['-', '+', ' ', '  -']) + t
            if r.random() < 0.2:
                t += r.choice(['x', ' ', 'e', 'e-', '.', 'p1'])
            cases.append(letter + ' ' + t)
        elif k < 0.9:                  # hex
            nd = r.randint(1, 30)
            ds = ''.join(r.choice('0123456789abcdefABCDEF') for _ in range(nd))
            p = r.randint(0, nd)
            t = r.choice(['0x', '0X']) + ds[:p] + ('.' if r.random() < 0.6 else '') + ds[p:]
            if r.random() < 0.8:
                t += r.choice('pP') + r.choice(['', '+', '-']) + str(r.randint(0, 1200))
            if r.random() < 0.3:
                t = '-' + t
            cases.append(letter + ' ' + t)
        else:                          # junk and words
            alphabet = '0123456789.eE+-xXpPinfatyINFATY() _'
            t = ''.join(r.choice(alphabet) for _ in range(r.randint(0, 12)))
            cases.append(letter + ' ' + t)
    return cases


def run(cmd, inp_file, out_file):
    """cmd with stdin from inp_file, stdout into out_file (in WSL through sh: wsl.exe and a pipe are slow); its lines"""
    if cmd[0] == 'wsl':
        # in and out through /tmp: a program of cbelle reads and writes in small pieces, slow on /mnt/c
        t = '/tmp/floatcmp%d' % os.getpid()
        line = 'cp %s %s.in && %s < %s.in > %s.out && cp %s.out %s && rm %s.in %s.out' % (
            wsl_path(inp_file), t, ' '.join(cmd[1:]), t, t, t, wsl_path(out_file), t, t)
        subprocess.run(['wsl', 'sh', '-c', line], check=True)
    else:
        with open(inp_file, 'rb') as i, open(out_file, 'wb') as o:
            subprocess.run(cmd, stdin=i, stdout=o, check=True)
    with open(out_file, 'rb') as f:
        return f.read().decode('latin-1').replace('\r\n', '\n').split('\n')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--count', type=int, default=20000)
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--targets', default='windows-x86,windows-x64,linux-x64,linux-x86')
    ap.add_argument('--keep', default=None)
    ap.add_argument('--sample', type=int, default=0, help='only this many of the cases, chosen at random')
    ap.add_argument('--only', default='PSF', help='P (printf), S (strtod), F (strtof)')
    a = ap.parse_args()
    r = random.Random(a.seed)
    cases = []
    if 'P' in a.only:
        cases += printf_cases(r, a.count)
    if 'S' in a.only:
        cases += strtod_cases(r, a.count // 2, 'S')
    if 'F' in a.only:
        cases += strtod_cases(r, a.count // 4, 'F')
    cases = [c.replace('\n', '\v') for c in cases]   # one case on a line
    if a.sample and a.sample < len(cases):
        cases = r.sample(cases, a.sample)
    tmp = a.keep or tempfile.mkdtemp(prefix='floatcmp')
    os.makedirs(tmp, exist_ok=True)
    inp = os.path.join(tmp, 'in.txt')
    with open(inp, 'w', newline='\n', encoding='latin-1') as f:
        f.write('\n'.join(cases) + '\n')
    drv = os.path.join(HERE, 'float_driver.c')
    ref_exe = os.path.join(tmp, 'ref')
    subprocess.run(['wsl', 'gcc', '-O1', '-o', wsl_path(ref_exe), wsl_path(drv)], check=True)
    ref = run(['wsl', wsl_path(ref_exe)], inp, os.path.join(tmp, 'out-glibc.txt'))
    cbelle = os.path.join(ROOT, 'bin', 'cbelle.exe')
    ok = True
    for t in a.targets.split(','):
        exe = os.path.join(tmp, 'drv-' + t + ('.exe' if t.startswith('windows') else ''))
        out = os.path.join(tmp, 'out-' + t + '.txt')
        if t.startswith('windows'):
            subprocess.run([cbelle, drv, exe, '--target', t, '-I', 'lib/windows', '-I', 'lib'], check=True, cwd=ROOT)
            if t == 'windows-arm64':
                got = run([sys.executable, os.path.join(ROOT, 'tools', 'a64_emu.py'), exe], inp, out)
            else:
                got = run([exe], inp, out)
        else:
            subprocess.run([cbelle, drv, exe, '--target', t, '-I', 'lib/linux/', '-I', 'lib/'], check=True, cwd=ROOT)
            got = run(['wsl', wsl_path(exe)], inp, out)
        bad = 0
        for i, c in enumerate(cases):
            g = got[i] if i < len(got) else '<missing>'
            if g != ref[i]:
                bad += 1
                if bad <= 15:
                    print('%s DIFF %r\n   glibc:  %r\n   cbelle: %r' % (t, c, ref[i][:300], g[:300]))
        print('%s: %d cases, %d differ' % (t, len(cases), bad))
        if bad:
            ok = False
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
