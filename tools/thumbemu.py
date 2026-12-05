"""A small emulator of Thumb-1 (the 16-bit instructions of ARMv6-M and bl), to test the programs of abelle_pico
without a board: the code and the data in the RAM from 0x20000000, the program called as the console calls it (bl to
its start, lr a mark: when the pc comes there, it has ended). A blx to an address of ext calls a Python function
with r0 .. r3 (its value goes into r0); calls lists them.

    e = Emu(image)            # the bytes of the program (the code at 0x20000000, the data behind it)
    e.run(steps)              # True when the program ended within the steps
    e.r32(address), e.r[7]
"""

RAM = 0x20000000
RAM_SIZE = 0x80000          # 512 KB: the Pico 2 (the Pico has 264 KB; the programs do not go higher)
STACK = 0x20070000          # the stack of a program, as the console of the Pico 2 gives it
END = 0xFFFFFFF0            # the return address of the program: it has ended


def sx(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v >> (bits - 1) else v


class Emu:
    def __init__(self, image, entry=RAM):
        self.mem = bytearray(RAM_SIZE)
        self.mem[0:len(image)] = image
        self.r = [0] * 16
        self.r[13] = STACK
        self.r[14] = END | 1
        self.r[15] = entry & ~1
        self.n = self.z = self.c = self.v = 0
        self.steps = 0
        self.ext = {}
        self.calls = []

    @property
    def pc(self):
        return self.r[15]

    # ---------- memory ----------
    def _at(self, a, size):
        o = (a & 0xFFFFFFFF) - RAM
        if o < 0 or o + size > RAM_SIZE:
            raise RuntimeError('memory at %08x (pc %08x)' % (a & 0xFFFFFFFF, self.r[15]))
        return o

    def r8(self, a):
        return self.mem[self._at(a, 1)]

    def r16(self, a):
        if a & 1:
            raise RuntimeError('halfword at %08x not aligned (pc %08x)' % (a, self.r[15]))
        o = self._at(a, 2)
        return self.mem[o] | self.mem[o + 1] << 8

    def r32(self, a):
        if a & 3:
            raise RuntimeError('word at %08x not aligned (pc %08x)' % (a, self.r[15]))
        o = self._at(a, 4)
        return int.from_bytes(self.mem[o:o + 4], 'little')

    def w8(self, a, v):
        self.mem[self._at(a, 1)] = v & 255

    def w16(self, a, v):
        if a & 1:
            raise RuntimeError('halfword at %08x not aligned (pc %08x)' % (a, self.r[15]))
        o = self._at(a, 2)
        self.mem[o:o + 2] = (v & 0xFFFF).to_bytes(2, 'little')

    def w32(self, a, v):
        if a & 3:
            raise RuntimeError('word at %08x not aligned (pc %08x)' % (a, self.r[15]))
        o = self._at(a, 4)
        self.mem[o:o + 4] = (v & 0xFFFFFFFF).to_bytes(4, 'little')

    # ---------- flags ----------
    def nz(self, v):
        v &= 0xFFFFFFFF
        self.n = v >> 31
        self.z = int(v == 0)
        return v

    def add_c(self, a, b, carry):
        """a + b + carry with the flags (adds, adcs, cmn; subs, sbcs, cmp as a + ~b + carry)"""
        u = (a & 0xFFFFFFFF) + (b & 0xFFFFFFFF) + carry
        s = sx(a, 32) + sx(b, 32) + carry
        r = u & 0xFFFFFFFF
        self.c = int(u >> 32 != 0)
        self.v = int(s != sx(r, 32))
        return self.nz(r)

    def sub_c(self, a, b, carry=1):
        return self.add_c(a, ~b & 0xFFFFFFFF, carry)

    def cond(self, c):
        n, z, cc, v = self.n, self.z, self.c, self.v
        return [z, not z, cc, not cc, n, not n, v, not v, cc and not z, not cc or z, n == v, n != v,
                not z and n == v, z or n != v, True, True][c]

    # ---------- the shifts ----------
    def shift(self, kind, v, amount, imm):
        """lsl 0, lsr 1, asr 2, ror 3 of v by amount, with C (imm: the encoding with an immediate: lsr/asr #0 is 32)"""
        v &= 0xFFFFFFFF
        if imm and kind in (1, 2) and amount == 0:
            amount = 32
        if amount == 0:
            return v
        if kind == 0:
            if amount <= 32:
                self.c = (v >> (32 - amount)) & 1
            else:
                self.c = 0
            return (v << amount) & 0xFFFFFFFF if amount < 32 else 0
        if kind == 1:
            self.c = (v >> (amount - 1)) & 1 if amount <= 32 else 0
            return v >> amount if amount < 32 else 0
        if kind == 2:
            s = sx(v, 32)
            if amount >= 32:
                self.c = (v >> 31) & 1
                return 0xFFFFFFFF if s < 0 else 0
            self.c = (v >> (amount - 1)) & 1
            return (s >> amount) & 0xFFFFFFFF
        amount &= 31
        if amount == 0:
            self.c = v >> 31
            return v
        r = ((v >> amount) | (v << (32 - amount))) & 0xFFFFFFFF
        self.c = r >> 31
        return r

    # ---------- the instructions ----------
    def branch(self, target):
        self.r[15] = target & 0xFFFFFFFE

    def bx(self, target, link, here):
        target &= 0xFFFFFFFF
        if link:
            self.r[14] = (here + 2) | 1
        if target in self.ext or (target & ~1) in self.ext:
            f = self.ext.get(target, self.ext.get(target & ~1))
            args = self.r[0:4]
            self.calls.append((target, list(args), self.r[13]))
            v = f(args)
            self.r[0] = (v or 0) & 0xFFFFFFFF
            for i in (1, 2, 3, 12):
                self.r[i] = 0xDEAD0000 + i       # a call may change them
            self.branch(self.r[14])
            return
        if not target & 1 and (target & ~1) != END:
            raise RuntimeError('bx to %08x: not Thumb (pc %08x)' % (target, here))
        self.branch(target)

    def step(self):
        pc = self.r[15]
        h = self.r16(pc)
        self.r[15] = pc + 2
        r = self.r
        top = h >> 11
        if top <= 2:                                    # lsls / lsrs / asrs #imm (lsls #0: movs)
            rd, rm, imm = h & 7, (h >> 3) & 7, (h >> 6) & 31
            r[rd] = self.nz(self.shift(top, r[rm], imm, True))
        elif top == 3:                                  # adds / subs reg or imm3
            rd, rn, x = h & 7, (h >> 3) & 7, (h >> 6) & 7
            b = x if h & 0x400 else r[x]
            r[rd] = self.sub_c(r[rn], b) if h & 0x200 else self.add_c(r[rn], b, 0)
        elif top <= 7:                                  # movs cmp adds subs #imm8
            rd, imm = (h >> 8) & 7, h & 255
            op = top - 4
            if op == 0:
                r[rd] = self.nz(imm)
            elif op == 1:
                self.sub_c(r[rd], imm)
            elif op == 2:
                r[rd] = self.add_c(r[rd], imm, 0)
            else:
                r[rd] = self.sub_c(r[rd], imm)
        elif h >> 10 == 0x10:                           # data processing
            op, rm, rd = (h >> 6) & 15, (h >> 3) & 7, h & 7
            a, b = r[rd], r[rm]
            if op == 0:
                r[rd] = self.nz(a & b)
            elif op == 1:
                r[rd] = self.nz(a ^ b)
            elif op in (2, 3, 4, 7):
                r[rd] = self.nz(self.shift({2: 0, 3: 1, 4: 2, 7: 3}[op], a, b & 255, False))
            elif op == 5:
                r[rd] = self.add_c(a, b, self.c)
            elif op == 6:
                r[rd] = self.sub_c(a, b, self.c)
            elif op == 8:
                self.nz(a & b)
            elif op == 9:
                r[rd] = self.sub_c(0, b)                # rsbs rd, rm, #0
            elif op == 10:
                self.sub_c(a, b)
            elif op == 11:
                self.add_c(a, b, 0)
            elif op == 12:
                r[rd] = self.nz(a | b)
            elif op == 13:
                r[rd] = self.nz(a * b)
            elif op == 14:
                r[rd] = self.nz(a & ~b)
            else:
                r[rd] = self.nz(~b)
        elif h >> 10 == 0x11:                           # add / cmp / mov high, bx, blx
            op = (h >> 8) & 3
            rm = (h >> 3) & 15
            rd = (h & 7) | ((h >> 4) & 8)
            vm = r[rm] + (4 if rm == 15 else 0)
            if op == 0:
                if rd == 15:
                    self.branch(r[15] + 2 + vm)
                else:
                    r[rd] = (r[rd] + (4 if rd == 15 else 0) + vm) & 0xFFFFFFFF
            elif op == 1:
                self.sub_c(r[rd], vm)
            elif op == 2:
                if rd == 15:
                    self.branch(vm)
                else:
                    r[rd] = vm & 0xFFFFFFFF
            else:
                self.bx(vm, h & 0x80, pc)
        elif top == 9:                                  # ldr literal
            rt = (h >> 8) & 7
            r[rt] = self.r32(((pc + 4) & ~3) + 4 * (h & 255))
        elif h >> 12 == 5:                              # load / store with a register
            op, rm, rn, rt = (h >> 9) & 7, (h >> 6) & 7, (h >> 3) & 7, h & 7
            a = (r[rn] + r[rm]) & 0xFFFFFFFF
            if op == 0:
                self.w32(a, r[rt])
            elif op == 1:
                self.w16(a, r[rt])
            elif op == 2:
                self.w8(a, r[rt])
            elif op == 3:
                r[rt] = sx(self.r8(a), 8) & 0xFFFFFFFF
            elif op == 4:
                r[rt] = self.r32(a)
            elif op == 5:
                r[rt] = self.r16(a)
            elif op == 6:
                r[rt] = self.r8(a)
            else:
                r[rt] = sx(self.r16(a), 16) & 0xFFFFFFFF
        elif h >> 13 == 3:                              # str / ldr (b) #imm5
            byte, load = (h >> 12) & 1, (h >> 11) & 1
            imm, rn, rt = (h >> 6) & 31, (h >> 3) & 7, h & 7
            a = (r[rn] + (imm if byte else 4 * imm)) & 0xFFFFFFFF
            if load:
                r[rt] = self.r8(a) if byte else self.r32(a)
            elif byte:
                self.w8(a, r[rt])
            else:
                self.w32(a, r[rt])
        elif h >> 12 == 8:                              # strh / ldrh #imm5
            imm, rn, rt = (h >> 6) & 31, (h >> 3) & 7, h & 7
            a = (r[rn] + 2 * imm) & 0xFFFFFFFF
            if h & 0x800:
                r[rt] = self.r16(a)
            else:
                self.w16(a, r[rt])
        elif h >> 12 == 9:                              # str / ldr [sp, #imm8]
            rt = (h >> 8) & 7
            a = (r[13] + 4 * (h & 255)) & 0xFFFFFFFF
            if h & 0x800:
                r[rt] = self.r32(a)
            else:
                self.w32(a, r[rt])
        elif h >> 12 == 10:                             # adr / add rd, sp, #imm8
            rd = (h >> 8) & 7
            base = r[13] if h & 0x800 else (pc + 4) & ~3
            r[rd] = (base + 4 * (h & 255)) & 0xFFFFFFFF
        elif h >> 8 == 0xB0:                            # add / sub sp, #imm7
            imm = 4 * (h & 127)
            r[13] = (r[13] - imm if h & 0x80 else r[13] + imm) & 0xFFFFFFFF
        elif h >> 9 == 0x5A:                            # push
            regs = [i for i in range(8) if h >> i & 1] + ([14] if h & 0x100 else [])
            sp = r[13] - 4 * len(regs)
            for i, k in enumerate(regs):
                self.w32(sp + 4 * i, r[k])
            r[13] = sp & 0xFFFFFFFF
        elif h >> 9 == 0x5E:                            # pop
            regs = [i for i in range(8) if h >> i & 1]
            sp = r[13]
            for i, k in enumerate(regs):
                r[k] = self.r32(sp + 4 * i)
            sp += 4 * len(regs)
            if h & 0x100:
                v = self.r32(sp)
                sp += 4
                r[13] = sp & 0xFFFFFFFF
                if not v & 1 and (v & ~1) != END:
                    raise RuntimeError('pop pc %08x: not Thumb (pc %08x)' % (v, pc))
                self.branch(v)
            else:
                r[13] = sp & 0xFFFFFFFF
        elif h >> 11 == 0x18:                           # stm rn!, {regs} (the start of cBelle: the arrays to 0)
            rn = (h >> 8) & 7
            a = r[rn]
            for i in range(8):
                if h >> i & 1:
                    self.w32(a, r[i])
                    a += 4
            r[rn] = a & 0xFFFFFFFF
        elif h >> 8 in (0xB2,):                         # sxth sxtb uxth uxtb
            op, rm, rd = (h >> 6) & 3, (h >> 3) & 7, h & 7
            v = r[rm]
            r[rd] = [sx(v, 16) & 0xFFFFFFFF, sx(v, 8) & 0xFFFFFFFF, v & 0xFFFF, v & 255][op]
        elif h == 0xBF00 or h == 0x46C0:
            pass
        elif h >> 12 == 13 and (h >> 8) & 15 < 14:      # b<cond>
            if self.cond((h >> 8) & 15):
                self.branch(pc + 4 + 2 * sx(h & 255, 8))
        elif h >> 11 == 0x1C:                           # b
            self.branch(pc + 4 + 2 * sx(h & 0x7FF, 11))
        elif h >> 11 == 0x1E:                           # bl (two halfwords)
            h2 = self.r16(pc + 2)
            if h2 >> 11 != 0x1F:
                raise RuntimeError('a 32-bit instruction %04x %04x at %08x' % (h, h2, pc))
            s = (h >> 10) & 1
            i1 = 1 - (((h2 >> 13) & 1) ^ s)
            i2 = 1 - (((h2 >> 11) & 1) ^ s)
            off = sx((s << 24) | (i1 << 23) | (i2 << 22) | ((h & 0x3FF) << 12) | ((h2 & 0x7FF) << 1), 25)
            r[14] = (pc + 4) | 1
            self.branch(pc + 4 + off)
        else:
            raise RuntimeError('an instruction %04x at %08x the emulator does not know' % (h, pc))
        r[15] &= 0xFFFFFFFF

    def run(self, steps):
        """True when the program has ended (the pc at its return address) within steps"""
        while self.steps < steps:
            if self.r[15] == END:
                return True
            self.step()
            self.steps += 1
        return self.r[15] == END


def load(path):
    """the image of a program of abelle_pico"""
    return open(path, 'rb').read()
