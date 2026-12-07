#!/usr/bin/env python3
"""cbrun without a board: a console of Asmonite, made after the real ones, on a pseudo terminal (Linux, macOS).

usage:
    python3 cbrun/fake_console.py <cbrun> <program> [--boot] [--board <board> <what H says>]

<program> is a program of cbelle for a board with its map next to it (<program>.map). cbrun is started on the
pseudo terminal; the console here answers its packets as the real ones do (P, R, E; with --boot O, W, C, B, X),
checks that the pieces in the RAM or the file in the flash are the program as the map lays it out, and after the
start writes a line as the program would, in the same write as its answer (as a board over USB does). cbrun must
show that line. With --board cbrun gets --board <board> and the console answers H with the text (as "Raspberry Pi
Pico 2"): when that is another board, cbrun must end before it loads anything. Exit code 0 and "OK", or a text and 1.
"""
import os
import pty
import select
import struct
import subprocess
import sys
import time
import tty
import zlib

LINE = b"hello from the fake board\r\n"


def fail(text):
    print("fake_console: " + text)
    sys.exit(1)


def load_map(path):
    pieces = []
    with open(path, encoding="latin-1") as f:
        for line in f:
            w = line.split()
            if len(w) == 4 and w[0] == "load" and int(w[3]) > 0:
                pieces.append((int(w[1], 16), int(w[2]), int(w[3])))
    return pieces


def packet(cmd, data=b""):
    body = cmd.encode() + struct.pack("<H", len(data)) + data
    return b"\x02" + body + struct.pack("<I", zlib.crc32(body))


def main():
    args = sys.argv[1:]
    board = says = None
    if "--board" in args:
        i = args.index("--board")
        if len(args) < i + 3:
            raise SystemExit(__doc__)
        board, says = args[i + 1], args[i + 2]
        del args[i:i + 3]
    if len(args) not in (2, 3) or (len(args) == 3 and args[2] != "--boot"):
        raise SystemExit(__doc__)
    cbrun, program = args[0], args[1]
    boot = len(args) == 3
    # the board the text names (as cbrun reads it), and whether it is another one
    named = None
    for start, b in (("Raspberry Pi Pico 2", "pico2"), ("Raspberry Pi Pico", "pico"), ("ESP32-C3", "esp32c3"),
                     ("ESP32-S31", "esp32s31")):
        if says and says.startswith(start):
            named = b
            break
    other = board is not None and named is not None and named != board
    with open(program, "rb") as f:
        code = f.read()
    pieces = load_map(program + ".map")
    if not pieces or pieces[0][1] != 0:
        fail("the map has no line load for the code")
    entry = pieces[0][0]
    name = os.path.basename(program).encode()

    master, slave = pty.openpty()
    tty.setraw(slave)
    port = os.ttyname(slave)
    cmd = [cbrun] + (["--board", board] if board else []) + [port, program] + (["--boot"] if boot else [])
    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    ram = {}                    # address -> bytes of each R
    flash = bytearray()
    file_info = None            # name, length, crc of O
    boot_name = None
    seen = []                   # the commands in their order
    out = b""
    buf = b""
    started = False
    end = time.time() + 15
    try:
        while time.time() < end:
            r, _, _ = select.select([master, proc.stdout], [], [], 0.1)
            if proc.stdout in r:
                got = os.read(proc.stdout.fileno(), 4096)
                if not got:
                    break
                out += got
                if started and LINE.rstrip() in out:
                    break
            if master not in r:
                continue
            buf += os.read(master, 4096)
            while True:
                p = buf.find(b"\x02")
                if p < 0:
                    buf = b""
                    break
                buf = buf[p:]
                if len(buf) < 4:
                    break
                n = buf[2] | (buf[3] << 8)
                if len(buf) < 8 + n:
                    break
                c, data, crc = chr(buf[1]), buf[4:4 + n], struct.unpack("<I", buf[4 + n:8 + n])[0]
                buf = buf[8 + n:]
                if crc != zlib.crc32(bytes([ord(c)]) + struct.pack("<H", n) + data):
                    fail("a packet %s with a wrong CRC" % c)
                seen.append(c)
                answer = packet("k")
                if c == "R":
                    if len(data) % 4 != 0 or len(data) < 8:
                        fail("R with %d bytes (an address and whole words wanted)" % len(data))
                    ram[struct.unpack("<I", data[:4])[0]] = data[4:]
                elif c == "E":
                    if struct.unpack("<I", data[:4])[0] != entry:
                        fail("E not at the start of the code")
                    for addr, off, length in pieces:
                        got = b"".join(ram[a] for a in sorted(ram) if addr <= a < addr + length + 3)
                        if got[:length] != code[off:off + length]:
                            fail("the RAM at 0x%08X is not the program" % addr)
                    answer += LINE
                    started = True
                elif c == "O":
                    file_info = (data[:20].rstrip(b"\0"), struct.unpack("<II", data[20:28]))
                    flash = bytearray(file_info[1][0])
                elif c == "W":
                    off = struct.unpack("<I", data[:4])[0]
                    flash[off:off + len(data) - 4] = data[4:]
                elif c == "C":
                    if zlib.crc32(bytes(flash)) != file_info[1][1]:
                        answer = packet("e", b"CRC of the file")
                elif c == "B":
                    boot_name = data.rstrip(b"\0")
                elif c == "X":
                    if not (file_info and file_info[0] == name == boot_name == data.rstrip(b"\0")):
                        fail("O, B and X not with the name of the program")
                    check_image(bytes(flash), pieces, code, entry)
                    answer += LINE
                    started = True
                elif c == "H":
                    answer = packet("k", says.encode()) if says else packet("e", b"Unknown packet.")
                elif c != "P":
                    fail("an unknown packet " + c)
                os.write(master, answer)
    finally:
        proc.kill()
        proc.wait()
        os.close(master)
        os.close(slave)
    text = out.decode("latin-1")
    if other:
        if started or "the board at this port is a " + says not in text:
            fail("another board (%s), but cbrun did not stop: %s" % (says, text.strip()))
        print("OK: %s --board %s at a %s: %s" % (os.path.basename(cbrun), board, says, text.splitlines()[0].strip()))
        return
    want = ["P", "R", "E"] if not boot else ["P", "O", "W", "C", "B", "X"]
    if board:
        want.insert(1, "H")
    if not started:
        fail("the program was not started; the packets: %s; cbrun said: %s" % ("".join(seen), text.strip()))
    order = [c for i, c in enumerate(seen) if i == 0 or c != seen[i - 1]]     # R R R -> R
    if order != want:
        fail("the packets %s, %s wanted" % ("".join(seen), " ".join(want)))
    if LINE.rstrip().decode() not in text:
        fail("cbrun did not show the first line of the program: " + text.strip())
    print("OK: %s %s%s (%s)" % (os.path.basename(cbrun), os.path.basename(program), " --boot" if boot else "",
                                text.splitlines()[0].strip()))


def check_image(img, pieces, code, entry):
    """the file of --boot: 0xE9, the segments, the entry, the checksum as the last byte of a multiple of 16"""
    if img[0] != 0xE9 or img[1] != len(pieces) or struct.unpack("<I", img[4:8])[0] != entry:
        fail("the head of the image")
    n, total = 24, 0xEF
    for addr, off, length in pieces:
        a, size = struct.unpack("<II", img[n:n + 8])
        if a != addr or size != (length + 3) // 4 * 4 or img[n + 8:n + 8 + length] != code[off:off + length]:
            fail("the segment at 0x%08X" % addr)
        for b in img[n + 8:n + 8 + size]:
            total ^= b
        n += 8 + size
    if len(img) % 16 != 0 or img[-1] != total:
        fail("the checksum of the image")


if __name__ == "__main__":
    main()
