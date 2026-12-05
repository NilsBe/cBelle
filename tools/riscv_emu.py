"""A program of cbelle for the ESP32-C3 or the ESP32-S31, run without a board: its bytes (the code and the data, one
piece from 0x40380000, the S31 from 0x2F000000) in the RISC-V emulator rvemu.py, the functions of the
console (lib/esp32c3/console.c from 0x403CC200, lib/esp32s31/console.c from 0x2F060200, 4 bytes each, called by
jalr) as Python functions: the text it prints, milliseconds (from the steps: 50 a millisecond), the files (in
memory), its arguments, exit. Its output goes to stdout as it is (the bytes); the exit code is the code of the
program.

    python riscv_emu.py <program> [--s31] [--args "text"] [--steps N]
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
# the core of the emulator: next to this file (the repository of cBelle), else in abelle/tests (Asmonite)
sys.path.insert(0, os.path.join(HERE, "..", "..", "abelle", "tests"))
sys.path.insert(0, HERE)
import rvemu                                        # noqa: E402

CONSOLE_C3 = 0x403CC200     # the first function of the console; 4 bytes each
CONSOLE_S31 = 0x2F060200
ARGS_C3 = 0x3FCA4000        # where the text of the arguments goes (in the RAM of the emulator, above the program)
ARGS_S31 = 0x2F036000


class Ended(Exception):
    def __init__(self, code):
        self.code = code


def run(path, args=b"", steps=200000000, files=None, out=None, s31=False):
    """the program until it ends: (its code, the text it printed)"""
    files = dict(files or {})
    printed = bytearray()
    e = rvemu.Emu(open(path, "rb").read(), s31=s31)
    args_at = ARGS_S31 if s31 else ARGS_C3
    for i, b in enumerate(args + b"\0"):
        e.w8(args_at + i, b)
    e.x[10] = args_at                               # a0: the text of the arguments, as the console calls it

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
        raise Ended(rvemu.sx(v[0], 32))

    def file_size(v):
        n = text_at(v[0])
        return len(files[n]) if n in files else -1

    def file_read(v):
        n = text_at(v[0])
        if n not in files:
            return -1
        d = files[n][v[2]:v[2] + v[3]]
        for i, b in enumerate(d):
            e.w8(v[1] + i, b)
        return len(d)

    def file_write(v):
        files[text_at(v[0])] = bytes(e.r8(v[1] + i) for i in range(v[2]))
        return 0

    fs = [exit_,
          lambda v: 6,                                          # console_version
          lambda v: put(bytes([v[0] & 255])),                   # put_char
          lambda v: -1,                                         # get_char: no input
          lambda v: -1,                                         # poll_char
          lambda v: put(text_at(v[0])),                         # print
          lambda v: e.steps // 50,                              # millis
          file_size, file_read, file_write,
          lambda v: -1,                                         # flash_read
          lambda v: args_at]                                    # args
    base = CONSOLE_S31 if s31 else CONSOLE_C3
    for i, f in enumerate(fs):
        e.ext[base + 4 * i] = f
    try:
        if not e.run(steps):
            return None, bytes(printed)
    except Ended as x:
        return x.code, bytes(printed)
    return rvemu.sx(e.x[10], 32), bytes(printed)


def main():
    a = sys.argv[1:]
    args, steps, s31 = b"", 200000000, False
    if "--s31" in a:
        a.remove("--s31")
        s31 = True
    while len(a) > 1 and a[-2] in ("--args", "--steps"):
        k, v = a[-2], a[-1]
        del a[-2:]
        if k == "--args":
            args = v.encode("latin-1")
        else:
            steps = int(v)
    code, _ = run(a[0], args, steps, None, sys.stdout.buffer, s31)
    if code is None:
        print("\n(the program did not end within %d steps)" % steps)
        sys.exit(124)
    sys.exit(code & 255)


if __name__ == "__main__":
    main()
