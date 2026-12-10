"""A small emulator of the Xtensa instructions abelle_esp32 makes (ESP32, call0), to test its programs without a
board. A callx8 (of a function at an address) goes to a Python function of Emu.ext (its address: the function, which
gets a10 .. a15 and gives the value for a10); a8 .. a15 are spoiled then, as a callee spoils them, and Emu.calls lists
the calls (address, a10 .. a15, a1, the word at a1 - 12).

It runs windowed code too (wlan/wlan_emu_test.py: the supplicant of the WiFi): call8 and a callx8 to an address that
is not in Emu.ext rotate the window by 8 (the callee's a0 .. a7 are the caller's a8 .. a15, a0 the way back), entry
sets its a1 from the caller's, retw gives the caller its registers back with a8 .. a15 = the callee's a0 .. a7.
There is no overflow: the registers are not written to the stack. Emu.call(address, args) calls such a function.

    python abelle/tests/xtemu.py file.bin [--steps N] [--trace]

The code goes to 0x40080000, the data behind it (from the map: load records) to 0x3FFB0000; the program comes as
the console calls it (callx8 from a caller whose a1 is 0x3FFC0000). It runs until it stays at a 'j .', returns
(retw to Emu.END) or the steps are used up. Stores outside the RAM (the
registers of the board) are listed. Used by esp32_tests.py.
"""

import sys

IRAM = 0x40080000
DRAM = 0x3FFB0000
STACK = 0x3FFC0000
M32 = 0xFFFFFFFF


def sx(v, bits):
    v &= (1 << bits) - 1
    return v - (1 << bits) if v >> (bits - 1) else v


class Emu:
    def __init__(self, code, data=b'', data_addr=DRAM):
        self.mem = {}
        for i, b in enumerate(code):
            self.mem[IRAM + i] = b
        for i, b in enumerate(data):
            self.mem[data_addr + i] = b
        self.sar = 0
        self.io = []          # (address, value) of the stores outside the RAM
        self.ext = {}         # callx8: address -> Python function(a10 .. a15) -> value for a10
        self.calls = []       # (address, a10 .. a15, a1, the word at a1 - 12) of each callx8
        self.steps = 0
        self.frames = []      # the registers of the callers of windowed calls
        # the program comes as the console calls it (callx8): a caller with its sp at STACK, a0 the end mark
        caller = [0] * 16
        caller[1] = STACK
        self.a = caller
        self.pc = self.wcall(IRAM, self.END)
        self.a[1] = STACK     # (entry takes the caller's; Emu.call starts its callers from this one)

    def ram(self, addr):
        return 0x3FFAE000 <= addr < 0x40000000 or IRAM <= addr < 0x400A0000

    def r8(self, addr):
        return self.mem.get(addr, 0)

    def r32(self, addr):
        if addr & 3:
            raise Exception('unaligned l32i at %08x' % addr)
        return sum(self.mem.get(addr + i, 0) << (8 * i) for i in range(4))

    def w32(self, addr, v):
        if addr & 3:
            raise Exception('unaligned s32i at %08x' % addr)
        if not self.ram(addr):
            self.io.append((addr, v & M32))
        for i in range(4):
            self.mem[addr + i] = (v >> (8 * i)) & 255

    def w8(self, addr, v):
        if IRAM <= addr < 0x400A0000:
            raise Exception('s8i into the IRAM at %08x' % addr)
        if not self.ram(addr):
            self.io.append((addr, v & 255))
        self.mem[addr] = v & 255

    B4CONST = [-1, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 16, 32, 64, 128, 256]
    B4CONSTU = [32768, 65536, 2, 3, 4, 5, 6, 7, 8, 10, 12, 16, 32, 64, 128, 256]
    RETURN = 0x400FFFF0       # the way back of Emu.call
    END = 0x400FFFE0          # the way back of the program (its retw when main ends)

    def wcall(self, target, ret):
        """a windowed call (call8, callx8): the window rotated by 8"""
        self.frames.append(self.a[:])
        self.a = self.a[8:16] + [0xBAD00000 + i for i in range(8)]
        self.a[0] = ret
        return target

    def call(self, addr, args, steps=50000000):
        """the windowed function at addr with args (a2 ..); its result (a2)"""
        caller = [0] * 16
        caller[1] = self.a[1]
        for i, v in enumerate(args):
            caller[10 + i] = v & M32
        self.a = caller
        self.pc = self.wcall(addr, self.RETURN)
        start = self.steps
        while self.pc != self.RETURN:
            if self.steps - start > steps:
                raise Exception('Emu.call: no end after %d steps (at %08x)' % (steps, self.pc))
            self.step()
            self.steps += 1
        return self.a[10]

    def step(self):
        pc = self.pc
        b0, b1, b2 = self.r8(pc), self.r8(pc + 1), self.r8(pc + 2)
        op0 = b0 & 15
        a = self.a
        t, s, r = b0 >> 4, b1 & 15, b1 >> 4
        if op0 >= 8:                                  # the narrow forms (2 bytes)
            n = pc + 2
            if op0 == 8:
                a[t] = self.r32(a[s] + 4 * r)          # l32i.n
            elif op0 == 9:
                self.w32(a[s] + 4 * r, a[t])           # s32i.n
            elif op0 == 0xA:
                a[r] = (a[s] + a[t]) & M32             # add.n
            elif op0 == 0xB:
                a[r] = (a[s] + (t if t else -1)) & M32  # addi.n
            elif op0 == 0xC:
                imm = ((t & 7) << 4) | r
                a[s] = (imm - 128 if imm >= 96 else imm) & M32   # movi.n
            elif op0 == 0xD:
                if b0 == 0x0D and b1 == 0xF0:
                    n = a[0]                           # ret.n
                elif b0 == 0x1D and b1 == 0xF0:
                    n = self.retw()                    # retw.n
                elif r == 0:
                    a[t] = a[s]                        # mov.n
                else:
                    raise Exception('unknown narrow %02x %02x at %08x' % (b0, b1, pc))
            else:
                raise Exception('unknown narrow %02x %02x at %08x' % (b0, b1, pc))
            self.pc = n
            return
        n = pc + 3
        w = b0 | (b1 << 8) | (b2 << 16)
        if op0 == 0:                                  # RRR
            op1, op2 = b2 & 15, b2 >> 4
            if op1 == 0 and op2 == 0 and r == 0 and t == 0xE:
                f = self.ext.get(a[s])                 # callx8
                if f is None:
                    if not IRAM <= a[s] < 0x400A0000:
                        raise Exception('callx8 to %08x: no function there at %08x' % (a[s], pc))
                    self.pc = self.wcall(a[s], pc + 3)
                    return
                args = a[10:16]
                self.calls.append((a[s], list(args), a[1], self.r32(a[1] - 12)))
                v = f(args)
                for i in range(8, 16):
                    a[i] = 0xDEAD0000 + i
                a[10] = v & M32
            elif op1 == 0 and op2 == 0 and r == 0 and t == 0xC:
                n = a[s]                               # callx0 (a pointer to a function of the program)
                a[0] = pc + 3
            elif op1 == 0 and op2 == 0 and r == 0 and s == 0 and t == 9:
                n = self.retw()                        # retw
            elif op1 == 0 and op2 == 0 and r == 0 and s == 0 and t == 8:
                n = a[0]                               # ret
            elif op1 == 0 and op2 == 0 and r == 2:
                pass                                   # memw, isync ...
            elif op1 == 0 and op2 == 4 and r == 4:
                self.sar = s | ((t & 1) << 4)          # ssai
            elif op1 == 0 and op2 == 4 and r == 0xF:
                v = a[s]
                a[t] = 32 - v.bit_length() if v else 32  # nsau
            elif op1 in (4, 5):
                sa = s | ((op1 & 1) << 4)              # extui ar, at, sa, mask
                a[r] = (a[t] >> sa) & ((1 << (op2 + 1)) - 1)
            elif op1 == 1 and op2 in (0, 1):
                sa = 32 - (t | ((op2 & 1) << 4))       # slli
                a[r] = (a[s] << sa) & M32
            elif op1 == 1 and op2 == 4:
                a[r] = a[t] >> s                       # srli
            elif op1 == 1 and op2 in (2, 3):
                a[r] = (sx(a[t], 32) >> (s | ((op2 & 1) << 4))) & M32   # srai
            elif op1 == 1 and op2 == 8:
                a[r] = (((a[s] << 32) | a[t]) >> self.sar) & M32   # src
            elif op1 == 3 and op2 == 8:
                if a[t] == 0:
                    a[r] = a[s]                        # moveqz
            elif op1 == 3 and op2 == 9:
                if a[t] != 0:
                    a[r] = a[s]                        # movnez
            elif op1 == 0 and op2 == 0xC:
                a[r] = (a[s] - a[t]) & M32             # sub
            elif op1 == 0 and op2 == 1:
                a[r] = a[s] & a[t]
            elif op1 == 0 and op2 == 2:
                a[r] = a[s] | a[t]
            elif op1 == 0 and op2 == 3:
                a[r] = a[s] ^ a[t]
            elif op1 == 0 and op2 == 6 and s == 0:
                a[r] = (-a[t]) & M32                   # neg
            elif op1 == 0 and op2 == 0xA:
                a[r] = (a[s] * 4 + a[t]) & M32         # addx4
            elif op1 == 0 and op2 == 9:
                a[r] = (a[s] * 2 + a[t]) & M32         # addx2
            elif op1 == 0 and op2 == 4 and r == 1 and t == 0:
                self.sar = 32 - (a[s] & 31)            # ssl
            elif op1 == 0 and op2 == 4 and r == 0 and t == 0:
                self.sar = a[s] & 31                   # ssr
            elif op1 == 1 and op2 == 0xA and t == 0:
                a[r] = (a[s] << (32 - self.sar)) & M32 if self.sar < 32 else a[s]   # sll
            elif op1 == 1 and op2 == 0xB and s == 0:
                a[r] = (sx(a[t], 32) >> self.sar) & M32   # sra
            elif op1 == 1 and op2 == 9 and s == 0:
                a[r] = (a[t] >> self.sar) & M32        # srl
            elif op1 == 2 and op2 == 8:
                a[r] = (a[s] * a[t]) & M32             # mull
            elif op1 == 2 and op2 in (0xC, 0xD, 0xE, 0xF):
                if a[t] == 0:
                    raise Exception('division by 0 at %08x' % pc)
                if op2 == 0xC:
                    v = a[s] // a[t]                   # quou
                elif op2 == 0xE:
                    v = a[s] % a[t]                    # remu
                else:
                    x, y = sx(a[s], 32), sx(a[t], 32)
                    q = abs(x) // abs(y) * (1 if (x < 0) == (y < 0) else -1)
                    v = q if op2 == 0xD else x - q * y  # quos, rems (toward 0)
                a[r] = v & M32
            else:
                raise Exception('unknown RRR %06x at %08x' % (w, pc))
        elif op0 == 1:
            imm = (w >> 8) - 65536
            a[t] = self.r32(((pc + 3) & ~3) + 4 * imm)     # l32r
        elif op0 == 2:
            imm = b2
            if r == 0:
                a[t] = self.r8(a[s] + imm)                 # l8ui
            elif r == 1:
                a[t] = self.r8(a[s] + 2 * imm) | (self.r8(a[s] + 2 * imm + 1) << 8)   # l16ui
            elif r == 9:
                a[t] = sx(self.r8(a[s] + 2 * imm) | (self.r8(a[s] + 2 * imm + 1) << 8), 16) & M32   # l16si
            elif r == 5:
                self.w8(a[s] + 2 * imm, a[t])              # s16i
                self.w8(a[s] + 2 * imm + 1, a[t] >> 8)
            elif r == 0xD:
                a[t] = (a[s] + (sx(imm, 8) << 8)) & M32    # addmi
            elif r == 2:
                a[t] = self.r32(a[s] + 4 * imm)            # l32i
            elif r == 4:
                self.w8(a[s] + imm, a[t])                  # s8i
            elif r == 6:
                self.w32(a[s] + 4 * imm, a[t])             # s32i
            elif r == 0xA:
                a[t] = sx((s << 8) | imm, 12) & M32        # movi
            elif r == 0xC:
                a[t] = (a[s] + sx(imm, 8)) & M32           # addi
            else:
                raise Exception('unknown LSAI %06x at %08x' % (w, pc))
        elif op0 == 5:
            off = sx(w >> 6, 18)
            target = ((pc & ~3) + 4 * off + 4)
            if (w >> 4) & 3 == 2:
                n = self.wcall(target, pc + 3)             # call8
            else:
                a[0] = pc + 3
                n = target                                 # call0
        elif op0 == 6:
            nn = (w >> 4) & 3
            m = (w >> 6) & 3
            if nn == 0:
                n = pc + 4 + sx(w >> 6, 18)                # j
            elif nn == 1:
                imm = sx(w >> 12, 12)
                v = sx(a[s], 32)
                if (m == 0 and v == 0) or (m == 1 and v != 0) or (m == 2 and v < 0) or (m == 3 and v >= 0):
                    n = pc + 4 + imm                       # beqz, bnez, bltz, bgez
            elif nn == 2:
                c = self.B4CONST[r]                        # beqi, bnei, blti, bgei
                v = sx(a[s], 32)
                if (m == 0 and v == c) or (m == 1 and v != c) or (m == 2 and v < c) or (m == 3 and v >= c):
                    n = pc + 4 + sx(b2, 8)
            elif nn == 3 and m == 0:
                a[s] = (self.frames[-1][s] - 8 * (w >> 12)) & M32   # entry: a1 from the caller's
            elif nn == 3 and m in (2, 3):
                c = self.B4CONSTU[r]                       # bltui, bgeui
                if (m == 2 and a[s] < c) or (m == 3 and a[s] >= c):
                    n = pc + 4 + sx(b2, 8)
            else:
                raise Exception('unknown BRI12 %06x at %08x' % (w, pc))
        elif op0 == 7:
            imm = sx(b2, 8)
            x, y = a[s], a[t]
            bit = t | ((r & 1) << 4)
            cond = {1: x == y, 9: x != y, 2: sx(x, 32) < sx(y, 32), 0xA: sx(x, 32) >= sx(y, 32), 3: x < y,
                    0xB: x >= y, 0: x & y == 0, 8: x & y != 0, 4: x & y == y, 0xC: x & y != y,
                    5: not (x >> (y & 31)) & 1, 0xD: bool((x >> (y & 31)) & 1),
                    6: not (x >> bit) & 1, 7: not (x >> bit) & 1, 0xE: bool((x >> bit) & 1),
                    0xF: bool((x >> bit) & 1)}.get(r)
            if cond is None:
                raise Exception('unknown branch %06x at %08x' % (w, pc))
            if cond:
                n = pc + 4 + imm
        else:
            raise Exception('unknown %06x at %08x' % (w, pc))
        self.pc = n

    def retw(self):
        """the end of a windowed call: the caller's registers, a8 .. a15 = the callee's a0 .. a7; the way back"""
        back = self.a[0]
        caller = self.frames.pop()
        caller[8:16] = self.a[0:8]
        self.a = caller
        return back

    def run(self, steps, trace=False):
        while self.steps < steps:
            pc = self.pc
            if trace:
                print('%08x  a2=%08x a3=%08x a1=%08x' % (pc, self.a[2], self.a[3], self.a[1]))
            self.step()
            self.steps += 1
            if self.pc == pc or self.pc == self.END:
                return True          # j . : the program stays here; or it has returned (main ended)
        return False


def load(binfile):
    """the code and the data of a program of abelle_esp32 (the map next to it: its load records)"""
    b = open(binfile, 'rb').read()
    mapfile = binfile[:-4] + '.map'
    code_size, data_addr = len(b), DRAM
    try:
        for line in open(mapfile):
            f = line.split()
            if f and f[0] == 'load' and int(f[1], 16) != IRAM:
                data_addr, off = int(f[1], 16), int(f[2])
                code_size = off
    except OSError:
        pass
    return b[:code_size], b[code_size:], data_addr


if __name__ == '__main__':
    code, data, addr = load(sys.argv[1])
    e = Emu(code, data, addr)
    steps = int(sys.argv[sys.argv.index('--steps') + 1]) if '--steps' in sys.argv else 1000000
    ended = e.run(steps, '--trace' in sys.argv)
    print('%s after %d steps' % ('stays' if ended else 'runs on', e.steps))
    for addr, v in e.io[:40]:
        print('  store %08x = %08x' % (addr, v))
