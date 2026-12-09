"""A small emulator of RV32IM (the instructions of 4 bytes that abelle_riscv makes), to test its programs without a
board: the RAM of the programs of the ESP32-C3 from 0x40380000 (the same RAM as 0x3FC80000: the stack of a program
lies there, as the console gives it), the program called as the console calls it (jalr to its start, ra a mark: when
the pc comes there, it has ended). A jalr to an address of ext calls a Python function with a0 .. a7 (its value goes
into a0); calls lists them.

    e = Emu(image)            # the bytes of the program (the code at 0x40380000, the data behind it)
    e.run(steps)              # True when the program ended within the steps
    e.r32(address), e.x[8]    # (s0: the frame of a function)
"""

IRAM = 0x40380000
DRAM = 0x3FC80000           # the same RAM seen from the bus of the data
RAM_SIZE = 0x28000          # 160 KB: the room of the programs, up to the WiFi service
STACK = 0x3FCA7FF0          # the stack of a program, as the console of the C3 gives it (PSTACK)
# the ESP32-S31 (Emu(image, s31=True)): one RAM of the programs from 0x2F000000 (320 KB), the stack from its top
S31_RAM = 0x2F000000
S31_RAM_SIZE = 0x50000
S31_STACK = 0x2F04FFF0
END = 0xFFFFFFF0            # the return address of the program: it has ended
M32 = 0xFFFFFFFF


def sx(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v >> (bits - 1) else v


class Emu:
    def __init__(self, image, entry=None, s31=False):
        if s31:
            self.bases, self.size, self.stack = (S31_RAM,), S31_RAM_SIZE, S31_STACK
        else:
            self.bases, self.size, self.stack = (IRAM, DRAM), RAM_SIZE, STACK
        self.mem = bytearray(self.size)
        self.mem[0:len(image)] = image
        self.x = [0] * 32
        self.x[2] = self.stack
        self.x[1] = END
        self.pc = self.bases[0] if entry is None else entry
        self.steps = 0
        self.ext = {}
        self.calls = []

    # ---------- memory ----------
    def _at(self, a, size):
        a &= M32
        for base in self.bases:
            o = a - base
            if 0 <= o and o + size <= self.size:
                return o
        raise RuntimeError('memory at %08x (pc %08x)' % (a, self.pc))

    def r8(self, a):
        return self.mem[self._at(a, 1)]

    def r32(self, a):
        if a & 3:
            raise RuntimeError('word at %08x not aligned (pc %08x)' % (a & M32, self.pc))
        o = self._at(a, 4)
        return int.from_bytes(self.mem[o:o + 4], 'little')

    def w8(self, a, v):
        self.mem[self._at(a, 1)] = v & 255

    def w32(self, a, v):
        if a & 3:
            raise RuntimeError('word at %08x not aligned (pc %08x)' % (a & M32, self.pc))
        o = self._at(a, 4)
        self.mem[o:o + 4] = (v & M32).to_bytes(4, 'little')

    def set(self, rd, v):
        if rd:
            self.x[rd] = v & M32

    # ---------- the instructions ----------
    def step(self):
        pc = self.pc
        w = self.r32(pc)
        op = w & 0x7F
        rd = (w >> 7) & 31
        f3 = (w >> 12) & 7
        rs1 = (w >> 15) & 31
        rs2 = (w >> 20) & 31
        f7 = w >> 25
        a, b = self.x[rs1], self.x[rs2]
        imm_i = sx(w >> 20, 12)
        nxt = pc + 4
        if op == 0x37:                                          # lui
            self.set(rd, w & 0xFFFFF000)
        elif op == 0x17:                                        # auipc
            self.set(rd, pc + (w & 0xFFFFF000))
        elif op == 0x13:
            if f3 == 0:
                self.set(rd, a + imm_i)                         # addi
            elif f3 == 2:
                self.set(rd, int(sx(a, 32) < imm_i))            # slti
            elif f3 == 3:
                self.set(rd, int(a < (imm_i & M32)))            # sltiu
            elif f3 == 4:
                self.set(rd, a ^ (imm_i & M32))                 # xori
            elif f3 == 6:
                self.set(rd, a | (imm_i & M32))
            elif f3 == 7:
                self.set(rd, a & (imm_i & M32))
            elif f3 == 1:
                self.set(rd, a << (rs2 & 31))                   # slli
            elif f7 == 0x20:
                self.set(rd, sx(a, 32) >> (rs2 & 31))           # srai
            else:
                self.set(rd, a >> (rs2 & 31))                   # srli
        elif op == 0x33 and f7 == 1:
            sa, sb = sx(a, 32), sx(b, 32)
            if f3 == 0:
                self.set(rd, a * b)                             # mul
            elif f3 == 4:                                       # div (towards 0; by 0: -1; overflow: the dividend)
                if b == 0:
                    self.set(rd, M32)
                elif sa == -0x80000000 and sb == -1:
                    self.set(rd, a)
                else:
                    q = abs(sa) // abs(sb)
                    self.set(rd, q if (sa < 0) == (sb < 0) else -q)
            elif f3 == 5:
                self.set(rd, M32 if b == 0 else a // b)         # divu
            elif f3 == 6:                                       # rem (the sign of the dividend)
                if b == 0:
                    self.set(rd, a)
                elif sa == -0x80000000 and sb == -1:
                    self.set(rd, 0)
                else:
                    r = abs(sa) % abs(sb)
                    self.set(rd, r if sa >= 0 else -r)
            elif f3 == 7:
                self.set(rd, a if b == 0 else a % b)            # remu
            else:
                raise RuntimeError('M instruction %08x at %08x' % (w, pc))
        elif op == 0x33:
            if f3 == 0:
                self.set(rd, a - b if f7 == 0x20 else a + b)
            elif f3 == 1:
                self.set(rd, a << (b & 31))
            elif f3 == 2:
                self.set(rd, int(sx(a, 32) < sx(b, 32)))
            elif f3 == 3:
                self.set(rd, int(a < b))
            elif f3 == 4:
                self.set(rd, a ^ b)
            elif f3 == 5:
                self.set(rd, sx(a, 32) >> (b & 31) if f7 == 0x20 else a >> (b & 31))
            elif f3 == 6:
                self.set(rd, a | b)
            else:
                self.set(rd, a & b)
        elif op == 0x03:
            addr = a + imm_i
            if f3 == 2:
                self.set(rd, self.r32(addr))                    # lw
            elif f3 == 4:
                self.set(rd, self.r8(addr))                     # lbu
            elif f3 == 0:
                self.set(rd, sx(self.r8(addr), 8))              # lb
            elif f3 == 5:
                self.set(rd, self.r8(addr) | (self.r8(addr + 1) << 8))              # lhu
            elif f3 == 1:
                self.set(rd, sx(self.r8(addr) | (self.r8(addr + 1) << 8), 16))      # lh
            else:
                raise RuntimeError('load %08x at %08x' % (w, pc))
        elif op == 0x23:
            addr = a + sx(((w >> 25) << 5) | ((w >> 7) & 31), 12)
            if f3 == 2:
                self.w32(addr, b)                               # sw
            elif f3 == 0:
                self.w8(addr, b)                                # sb
            elif f3 == 1:
                self.w8(addr, b)                                # sh
                self.w8(addr + 1, b >> 8)
            else:
                raise RuntimeError('store %08x at %08x' % (w, pc))
        elif op == 0x63:
            d = sx(((w >> 31) << 12) | (((w >> 7) & 1) << 11) | (((w >> 25) & 0x3F) << 5) | (((w >> 8) & 15) << 1), 13)
            sa, sb = sx(a, 32), sx(b, 32)
            take = {0: a == b, 1: a != b, 4: sa < sb, 5: sa >= sb, 6: a < b, 7: a >= b}.get(f3)
            if take is None:
                raise RuntimeError('branch %08x at %08x' % (w, pc))
            if take:
                nxt = pc + d
        elif op == 0x6F:                                        # jal
            d = sx(((w >> 31) << 20) | (((w >> 12) & 0xFF) << 12) | (((w >> 20) & 1) << 11) |
                   (((w >> 21) & 0x3FF) << 1), 21)
            self.set(rd, pc + 4)
            nxt = pc + d
        elif op == 0x67:                                        # jalr
            target = (a + imm_i) & ~1 & M32
            if target in self.ext:
                args = self.x[10:18]
                self.calls.append((target, list(args)))
                self.set(10, self.ext[target](args))
                self.set(rd, pc + 4)
                nxt = pc + 4 if rd else self.x[1]
            else:
                self.set(rd, pc + 4)
                nxt = target
        else:
            raise RuntimeError('instruction %08x at %08x' % (w, pc))
        self.pc = nxt & M32

    def run(self, steps):
        while self.steps < steps:
            if self.pc == END:
                return True
            self.step()
            self.steps += 1
        return self.pc == END


def load(path):
    return open(path, 'rb').read()
