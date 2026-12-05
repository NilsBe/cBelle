"""A program of cbelle for the ESP32, run without a board: the code (IRAM from 0x40080000) and the data (DRAM from
0x3FFB0000, from the load lines of its map) in the Xtensa emulator xtemu.py, the functions of the
console (lib/esp32/console.c, #pragma at from 0x4009C800, 4 bytes each, called by callx8) as Python functions: the
text it prints, milliseconds (from the steps: 50 a millisecond), the files (in memory), its arguments, exit. Its
output goes to stdout as it is (the bytes); the exit code is the code of the program.

    python esp32_emu.py <program> [--args "text"] [--steps N]

(the map is <program>.map)
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
# the core of the emulator: next to this file (the repository of cBelle), else in abelle/tests (Asmonite)
sys.path.insert(0, os.path.join(HERE, "..", "..", "abelle", "tests"))
sys.path.insert(0, HERE)
import xtemu                                        # noqa: E402

CONSOLE = 0x4009C800        # the first function of the console; 4 bytes each
ARGS_AT = 0x3FFAE100        # where the text of the arguments goes


class Ended(Exception):
    def __init__(self, code):
        self.code = code


def load(path):
    """the code, the data and their address (the map: its load lines)"""
    b = open(path, "rb").read()
    code_size, data_addr = len(b), xtemu.DRAM
    for line in open(path + ".map"):
        f = line.split()
        if f and f[0] == "load" and int(f[1], 16) != xtemu.IRAM:
            data_addr, code_size = int(f[1], 16), int(f[2])
    return b[:code_size], b[code_size:], data_addr


def run(path, args=b"", steps=200000000, files=None, out=None):
    """the program until it ends: (its code, the text it printed)"""
    files = dict(files or {})
    printed = bytearray()
    code, data, addr = load(path)
    e = xtemu.Emu(code, data, addr)
    for i, b in enumerate(args + b"\0"):
        e.mem[ARGS_AT + i] = b

    def text_at(a):
        s = bytearray()
        while e.r8(a):
            s.append(e.r8(a))
            a += 1
        return bytes(s)

    def put(bs):
        printed.extend(bs)
        if out:
            out.write(bs)
            out.flush()
        return 0

    def exit_(v):
        raise Ended(xtemu.sx(v[0], 32))

    def file_size(v):
        n = text_at(v[0])
        return len(files[n]) if n in files else -1

    def file_read(v):
        n = text_at(v[0])
        if n not in files:
            return -1
        d = files[n][v[2]:v[2] + v[3]]
        for i, b in enumerate(d):
            e.mem[v[1] + i] = b
        return len(d)

    def file_write(v):
        files[text_at(v[0])] = bytes(e.r8(v[1] + i) for i in range(v[2]))
        return 0

    fs = [exit_,
          lambda v: 2,                                          # console_version
          lambda v: put(bytes([v[0] & 255])),                   # put_char
          lambda v: -1,                                         # get_char: no input
          lambda v: -1,                                         # poll_char
          lambda v: put(text_at(v[0])),                         # print
          lambda v: e.steps // 50,                              # millis
          file_size, file_read, file_write,
          lambda v: -1,                                         # flash_read
          lambda v: ARGS_AT]                                    # args
    for i, f in enumerate(fs):
        e.ext[CONSOLE + 4 * i] = f
    try:
        if not e.run(steps):
            return None, bytes(printed)
    except Ended as x:
        return x.code, bytes(printed)
    return xtemu.sx(e.a[2], 32), bytes(printed)


def main():
    a = sys.argv[1:]
    args, steps = b"", 200000000
    while len(a) > 1 and a[-2] in ("--args", "--steps"):
        k, v = a[-2], a[-1]
        del a[-2:]
        if k == "--args":
            args = v.encode("latin-1")
        else:
            steps = int(v)
    code, _ = run(a[0], args, steps, None, sys.stdout.buffer)
    if code is None:
        print("\n(the program did not end within %d steps)" % steps)
        sys.exit(124)
    sys.exit(code & 255)


if __name__ == "__main__":
    main()
