#!/usr/bin/env python3
"""cbrun prepare without a board: a Pico or Pico 2, made after the real ones, on a pseudo terminal (Linux): the console
of Asmonite and the drive of its USB boot (BOOTSEL).

usage:
    python3 cbrun/fake_pico.py <cbrun> pico|pico2 <folder> [--console none|old|same] [--fs none|empty|help]
                               [--w] [--force] [--no-port]

<folder> is the one with <board>.uf2, <board>.help, consoles.txt and infineon/ (cbrun/consoles). cbrun prepare is
started on the pseudo terminal with USER=../tmp/fakepico-<pid>: its path /media/$USER/RPI-RP2/ is then
/tmp/fakepico-<pid>/RPI-RP2/, the drive here (cbrun is not changed for the test).

--console: none (default: the Pico waits in its USB boot, its drive is there from the start), an old console (packet K
gives another CRC) or this one (cbrun must not write it again, unless --force). When the port goes to 1200 baud the
console restarts in the USB boot: the drive comes (INFO_UF2.TXT with the Board-ID); a whole UF2 file on it goes into
the flash (its blocks are checked: the magic words, the family, the addresses, the numbers), the drive goes, the new
console answers. --fs: the file system then: none (cbrun must make one), an empty one (default), one with the files
already (help.txt, on a W also the files of its WiFi chip: nothing may be written). --w: a Pico W or Pico 2 W (packet H
says so): the three files of infineon/ must be on it at the end; else help.txt without the lines of WiFi. Exit code 0
and "OK", or a text and 1.
"""
import os
import pty
import select
import shutil
import struct
import subprocess
import sys
import termios
import time
import tty
import zlib

FAMILY = {"pico": 0xE48BFF56, "pico2": 0xE48BFF59}
LABEL = {"pico": "RPI-RP2", "pico2": "RP2350"}
WIFI = ["43439A0.bin", "43439A0_clm.bin", "nvram_rp2040.bin"]
FS_BYTES = 0x180000
NO_FS = b"no file system (format)"


def fail(text):
    print("fake_pico: " + text)
    sys.exit(1)


def packet(cmd, data=b""):
    body = cmd.encode() + struct.pack("<H", len(data)) + data
    return b"\x02" + body + struct.pack("<I", zlib.crc32(body))


def without_wifi(text):
    """BoardFiles.HelpWithoutWifi: the lines of wlan, name and passwd left out"""
    keep = [line for line in text.splitlines(True) if not line.lstrip(b" \t").startswith((b"wlan ", b"name ",
                                                                                          b"passwd "))]
    return b"".join(keep)


def option(args, name, default):
    if name not in args:
        return default
    i = args.index(name)
    value = args[i + 1]
    del args[i:i + 2]
    return value


def uf2_payload(data, family):
    """the bytes for the flash out of the UF2 blocks (checked), from 0x10000000 on"""
    if len(data) % 512 != 0 or not data:
        fail("the UF2 file has %d bytes" % len(data))
    total = len(data) // 512
    out = bytearray()
    for i in range(total):
        b = data[i * 512:(i + 1) * 512]
        m0, m1, flags, addr, size, num, count, fam = struct.unpack("<8I", b[:32])
        if m0 != 0x0A324655 or m1 != 0x9E5D5157 or struct.unpack("<I", b[508:])[0] != 0x0AB16F30:
            fail("block %d of the UF2 file: wrong magic words" % i)
        if fam != family or not flags & 0x2000 or num != i or count != total or size != 256 or \
                addr != 0x10000000 + i * 256:
            fail("block %d of the UF2 file: family %08x flags %x number %d/%d address %08x" % (i, fam, flags, num,
                                                                                                count, addr))
        out += b[32:32 + size]
    return bytes(out)


def main():
    args = sys.argv[1:]
    start = option(args, "--console", "none")
    fs = option(args, "--fs", "empty")
    w = "--w" in args
    force = "--force" in args
    no_port = "--no-port" in args       # cbrun prepare - <board>: the Pico in its USB boot, only the console
    for flag in ("--w", "--force", "--no-port"):
        if flag in args:
            args.remove(flag)
    if len(args) != 3 or args[1] not in FAMILY or start not in ("none", "old", "same") or \
            fs not in ("none", "empty", "help") or (no_port and start != "none"):
        raise SystemExit(__doc__)
    cbrun, board, folder = args
    family = FAMILY[board]
    with open(os.path.join(folder, board + ".uf2"), "rb") as f:
        console_bytes = uf2_payload(f.read(), family)
    with open(os.path.join(folder, "consoles.txt")) as f:
        line = [x.split() for x in f if x.split() and x.split()[0] == board][0]
    length, crc = int(line[1]), int(line[6], 16)
    console_bytes = console_bytes[:length]
    if zlib.crc32(console_bytes) != crc:
        fail("the console in the UF2 file does not have the CRC of consoles.txt")
    with open(os.path.join(folder, board + ".help"), "rb") as f:
        help_text = f.read()
    want = {b"help.txt": help_text if w else without_wifi(help_text)}
    if w:
        for name in WIFI:
            with open(os.path.join(folder, "infineon", name), "rb") as f:
                want[name.encode()] = f.read()

    flash = None if start == "none" else (console_bytes if start == "same" else
                                          console_bytes[:-1] + bytes([console_bytes[-1] ^ 1]))
    files = None if fs == "none" else ({} if fs == "empty" else dict(want))
    open_file = None
    seen = []
    base = "/tmp/fakepico-%d" % os.getpid()
    drive = os.path.join(base, LABEL[board])
    if os.path.exists(base):
        shutil.rmtree(base)
    os.makedirs(base)

    def drive_on():
        os.makedirs(drive)
        with open(os.path.join(drive, "INFO_UF2.TXT"), "w") as f:
            f.write("UF2 Bootloader v3.0\nModel: Raspberry Pi %s\nBoard-ID: %s\n" % (
                "RP2" if board == "pico" else "RP2350", "RPI-RP2" if board == "pico" else "RP2350"))

    if flash is None:
        drive_on()
    master, slave = pty.openpty()
    tty.setraw(slave)
    port = os.ttyname(slave)
    env = dict(os.environ, USER="../" + base.lstrip("/"))
    command = [cbrun, "prepare", "-" if no_port else port, board, folder] + (["--force"] if force else [])
    proc = subprocess.Popen(command,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, env=env)
    flashed = False
    speed = None
    out, buf = b"", b""
    end = time.time() + 60
    try:
        while time.time() < end:
            # the port goes to 1200 baud: the console restarts in the USB boot (the port keeps the rate until cbrun
            # opens it again: only the change counts)
            now = termios.tcgetattr(master)[5]
            if now == termios.B1200 and speed != termios.B1200 and flash is not None and not os.path.exists(drive):
                drive_on()
                flash = None
                seen.append("1200")
            speed = now
            # a whole UF2 file on the drive: into the flash, the drive goes, the console runs
            uf2 = os.path.join(drive, "asmonite.uf2")
            if os.path.exists(uf2) and os.path.getsize(uf2) == ((length + 255) // 256) * 512:
                time.sleep(0.1)
                with open(uf2, "rb") as f:
                    flash = uf2_payload(f.read(), family)[:length]
                shutil.rmtree(drive)
                flashed = True
                seen.append("uf2")
            r, _, _ = select.select([master, proc.stdout], [], [], 0.05)
            if proc.stdout in r:
                got = os.read(proc.stdout.fileno(), 4096)
                if not got:
                    break
                out += got
            if master not in r:
                continue
            buf += os.read(master, 8192)
            while buf:
                if buf[0] != 0x02:
                    buf = buf[1:]
                    continue
                if len(buf) < 4:
                    break
                n = buf[2] | (buf[3] << 8)
                if len(buf) < 8 + n:
                    break
                c, data, crc_got = chr(buf[1]), buf[4:4 + n], struct.unpack("<I", buf[4 + n:8 + n])[0]
                buf = buf[8 + n:]
                if crc_got != zlib.crc32(bytes([ord(c)]) + struct.pack("<H", n) + data):
                    fail("a packet %s with a wrong CRC" % c)
                if flash is None:
                    continue                    # in the USB boot: no console
                if not seen or seen[-1] != c:
                    seen.append(c)
                answer = packet("k")
                if c == "P":
                    answer = packet("k", b"Asmonite console 7")
                elif c == "K":
                    at, count = struct.unpack("<II", data)
                    if at != 0 or count != length:
                        fail("K at 0x%x for %d bytes, 0 and %d wanted" % (at, count, length))
                    answer = packet("k", struct.pack("<I", zlib.crc32(flash)))
                elif c == "H":
                    answer = packet("k", b"Raspberry Pi Pico" + (b" 2" if board == "pico2" else b"") +
                                    (b" W" if w else b""))
                elif c == "F":
                    if files is None:
                        answer = packet("e", NO_FS)
                    else:
                        used = sum((len(v) + 4095) // 4096 * 4096 for v in files.values())
                        answer = packet("f", struct.pack("<III", len(files), used, FS_BYTES - used) + bytes(20))
                elif c == "M":
                    files = {}
                elif c == "L":
                    answer = packet("l", b"".join(k.ljust(20, b"\0") + struct.pack("<II", len(v), zlib.crc32(v))
                                                  for k, v in files.items()))
                elif c == "O":
                    size, want_crc = struct.unpack("<II", data[20:28])
                    open_file = [data[:20].rstrip(b"\0"), want_crc, bytearray(size)]
                elif c == "W":
                    at = struct.unpack("<I", data[:4])[0]
                    open_file[2][at:at + len(data) - 4] = data[4:]
                elif c == "C":
                    if zlib.crc32(bytes(open_file[2])) != open_file[1]:
                        answer = packet("e", b"the CRC of the file")
                    else:
                        files[open_file[0]] = bytes(open_file[2])
                else:
                    fail("an unknown packet " + c)
                os.write(master, answer)
        proc.wait(timeout=5)
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
        os.close(master)
        os.close(slave)
        shutil.rmtree(base, ignore_errors=True)

    text = out.decode("latin-1").strip()
    if proc.returncode != 0:
        fail("cbrun ended with %s: %s" % (proc.returncode, text))
    want_flash = start != "same" or force
    if flashed != want_flash:
        fail("the console was %swritten: %s" % ("" if flashed else "not ", text))
    if flash != console_bytes:
        fail("the flash is not the console")
    if no_port:
        if seen != ["uf2"]:
            fail("with the port -: only the UF2 file, not %s" % " ".join(seen))
        print("OK: %s, port -: %s" % (board, " ".join(seen)))
        return
    for name, data in want.items():
        if files is None or files.get(name) != data:
            fail("%s on the board is not the one wanted: %s" % (name.decode(), text))
    if ("M" in seen) != (fs == "none"):
        fail("a file system made: %s, for --fs %s" % ("M" in seen, fs))
    if ("O" in seen) != (fs != "help"):
        fail("files written: %s, for --fs %s" % ("O" in seen, fs))
    print("OK: %s%s, console %s, fs %s%s: %s" % (board, " W" if w else "", start, fs, " --force" if force else "",
                                                 " ".join(seen)))


if __name__ == "__main__":
    main()
