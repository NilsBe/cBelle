"""A program of cbelle for the Pico, run without a board: the image (the code at 0x20000000, the data behind it) in
the Thumb-1 emulator thumbemu.py, the functions of the console (lib/pico/console.c, #pragma at) as
Python functions at their addresses: the text it prints, milliseconds (from the steps: 50 a millisecond), the files
(in memory), its arguments, exit. Its output goes to stdout as it is (the bytes); the exit code is the code of the program ("Program
ended (code n)" of the console).

    python pico_emu.py <program> [--pico2] [--args "text"] [--steps N] [--file name=path ...]

--pico2: the console of the Pico 2 (its functions from 0x20079E00, lib/pico2/console.c); else the one of the Pico.

The programs of the WiFi (wl_call of the console) do not run here: their function is not there.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
# the core of the emulator: next to this file (the repository of cBelle), else in abelle/tests (Asmonite)
sys.path.insert(0, os.path.join(HERE, "..", "..", "abelle", "tests"))
sys.path.insert(0, HERE)
import thumbemu                                     # noqa: E402

CONSOLE = 0x20039E00        # the first function of the console of the Pico; 16 bytes each
CONSOLE2 = 0x20079E00       # the same of the Pico 2
ARGS_AT = 0x2006F000        # where the text of the arguments goes (below the stack)


class Ended(Exception):
    def __init__(self, code):
        self.code = code


def text_at(e, a):
    s = bytearray()
    while e.r8(a):
        s.append(e.r8(a))
        a += 1
    return bytes(s)


def run(image, args=b"", steps=200000000, files=None, out=None, console=CONSOLE):
    """the program until it ends: (its code, the text it printed)"""
    files = dict(files or {})
    printed = bytearray()
    e = thumbemu.Emu(image)
    e.mem[ARGS_AT - thumbemu.RAM:ARGS_AT - thumbemu.RAM + len(args) + 1] = args + b"\0"

    def put(bs):
        printed.extend(bs)
        if out:
            out.write(bs)
            out.flush()

    def exit_(v):
        raise Ended(thumbemu.sx(v[0], 32))

    def file_size(v):
        n = text_at(e, v[0])
        return len(files[n]) if n in files else -1

    def file_read(v):
        n = text_at(e, v[0])
        if n not in files:
            return -1
        d = files[n][v[2]:v[2] + v[3]]
        for i, b in enumerate(d):
            e.mem[v[1] - thumbemu.RAM + i] = b
        return len(d)

    def file_write(v):
        files[text_at(e, v[0])] = bytes(e.mem[v[1] - thumbemu.RAM:v[1] - thumbemu.RAM + v[2]])
        return 0

    fs = [exit_,
          lambda v: 5,                                          # console_version
          lambda v: put(bytes([v[0] & 255])),                   # put_char
          lambda v: -1,                                         # get_char: no input
          lambda v: -1,                                         # poll_char
          lambda v: put(text_at(e, v[0])),                      # print
          lambda v: e.steps // 50,                              # millis
          file_size, file_read, file_write,
          lambda v: -1,                                         # flash_read
          lambda v: ARGS_AT,                                    # args
          lambda v: 0]                                          # led
    for i, f in enumerate(fs):
        e.ext[console + 16 * i + 1] = f
    try:
        if not e.run(steps):
            return None, bytes(printed)
    except Ended as x:
        return x.code, bytes(printed)
    return thumbemu.sx(e.r[0], 32), bytes(printed)


def main():
    a = sys.argv[1:]
    console = CONSOLE
    if "--pico2" in a:
        a.remove("--pico2")
        console = CONSOLE2
    args, steps, files = b"", 200000000, {}
    while len(a) > 1 and a[-2] in ("--args", "--steps", "--file"):
        k, v = a[-2], a[-1]
        del a[-2:]
        if k == "--args":
            args = v.encode("latin-1")
        elif k == "--steps":
            steps = int(v)
        else:
            n, p = v.split("=", 1)
            files[n.encode()] = open(p, "rb").read()
    image = open(a[0], "rb").read()
    code, _ = run(image, args, steps, files, sys.stdout.buffer, console)
    if code is None:
        print("\n(the program did not end within %d steps)" % steps)
        sys.exit(124)
    sys.exit(code & 255)


if __name__ == "__main__":
    main()
