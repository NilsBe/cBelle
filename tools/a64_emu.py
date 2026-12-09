"""A program of cbelle for Windows on ARM64 (--target windows-arm64), run without such a computer: the exe (PE32+) in an
emulator of the A64 instructions cbelle writes, the functions of the DLLs it imports as Python functions: the console
(GetStdHandle, WriteFile, ReadFile), files in the current folder (CreateFileA, ReadFile, WriteFile, GetFileSize,
SetFilePointer, CloseHandle), the heap, the command line, the time (from the steps: 1000 a millisecond, from 1000000
on), ExitProcess; of msvcrt.dll printf, sprintf, strlen, fflush, malloc, calloc, realloc, free; of user32.dll
CharUpperA. Its output goes to stdout as it is (the bytes); the exit code is the code of the program. A function it does not know ends the run with a
message (exit code 99).

    python a64_emu.py <program.exe> [<argument> ...] [--steps N]

As Windows does for an exe that does not say "large address aware", everything is below 2 GB: the exe from
0x00400000, the stack below 0x00300000, the heap from 0x10000000.
"""
import os
import struct
import sys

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
            if (w >> 30) != 2 or (w >> 26) & 1:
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
                raise Fault("load/store of the vector registers 0x%08x" % w)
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
        raise Fault("an instruction the emulator does not know: 0x%08x" % w)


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
        """printf: %d %i %u %x %X %c %s %% with flags, width and precision; ll in front: 64 bits (%lld)"""
        out = bytearray()
        i, k = 0, first
        while i < len(fmt):
            c = fmt[i]
            if c != 37 or i + 1 >= len(fmt):
                out.append(c)
                i += 1
                continue
            j = i + 1
            while j < len(fmt) and fmt[j] in b"-+ 0#.0123456789l":
                j += 1
            wide = b"ll" in fmt[i:j]                    # %lld, %llu, %llx: 64 bits
            spec = fmt[i:j].replace(b"l", b"").decode("latin-1")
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
            else:
                raise Fault("printf: %%%s" % conv)
        return bytes(out)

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
            if h in (0xFFFFFFF5, 0xFFFFFFF4):
                self.write_out(data)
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
            if f:
                f.close()
            return 1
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
        if name == "printf":
            s = self.format(m.text(x[0]), 1)
            self.write_out(s)
            return len(s)
        if name == "sprintf":
            s = self.format(m.text(x[1]), 2)
            m.put(x[0], s + b"\0")
            return len(s)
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
