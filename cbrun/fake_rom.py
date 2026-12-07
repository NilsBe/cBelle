#!/usr/bin/env python3
"""cbrun prepare without a board: an ESP chip, made after the real ones, on a pseudo terminal (Linux, macOS): its
boot ROM and the console of Asmonite.

usage:
    python3 cbrun/fake_rom.py <cbrun> <board> <folder> [--console none|old|same] [--fs none|empty|help]
                              [--refuse <block>] [--chip <id>] [--force]

<board> is esp32, esp32s3, esp32c3 or esp32s31, <folder> the one with <board>.img and <board>.help (cbrun/consoles).
cbrun prepare is started on the pseudo terminal.

--console: what the flash has at first: no console (default; the packets of cbrun get no answer), an old one (packet K
gives another CRC) or this one (cbrun must not write it again, unless --force). The boot ROM answers the SLIP commands
as the real ones do (SYNC, GET_SECURITY_INFO - the ESP32 does not know it -, READ_REG with the magic word of the ROM
and the registers of SPI1 for the JEDEC id, WRITE_REG, SPI_ATTACH, FLASH_BEGIN, FLASH_DATA) and checks the checksums
and the order of the blocks; after the last block the console of the image runs. The ESP32 first starts from its
flash twice ("boot:0x13"), then in its download mode: cbrun has to reset it again.
--fs: the file system then: none (cbrun must make one, packet M), an empty one (default; help.txt must come), one
with help.txt already (it must stay). At the end the file system must have help.txt with the bytes of <board>.help.
--refuse: that block is refused once (error 7, as a wrong checksum). --chip: the chip says this id instead (cbrun must
refuse to go on). Exit code 0 and "OK", or a text and 1.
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

CHIPS = {"esp32": (0, 0x1000), "esp32s3": (9, 0), "esp32c3": (5, 0), "esp32s31": (32, 0x2000)}
MAGIC = {0: 0x00F01D83, 9: 9}
SPI_BASE = {0: 0x3FF42000, 9: 0x60002000, 32: 0x20501000}
WDT_CONFIG0 = {9: 0x60008098, 5: 0x60008090, 32: 0x20801000}
JEDEC = 0x1640EF                # Winbond, 4 MB
FS_BYTES = 0x300000             # the room of the files
BOOT_FLASH = b"ets Jun  8 2016 00:22:57\r\n\r\nrst:0x1 (POWERON_RESET),boot:0x13 (SPI_FAST_FLASH_BOOT)\r\n"
BOOT_DOWNLOAD = (b"ets Jun  8 2016 00:22:57\r\n\r\nrst:0x1 (POWERON_RESET),boot:0x3 "
                 b"(DOWNLOAD_BOOT(UART0/UART1/SDIO_REI_REO_V2))\r\nwaiting for download\r\n")
NO_FS = b"There is no file system in the flash yet: format makes one.\r\n"


def fail(text):
    print("fake_rom: " + text)
    sys.exit(1)


def slip(data):
    return b"\xc0" + data.replace(b"\xdb", b"\xdb\xdd").replace(b"\xc0", b"\xdb\xdc") + b"\xc0"


def unslip(data):
    return data.replace(b"\xdb\xdc", b"\xc0").replace(b"\xdb\xdd", b"\xdb")


def rom_answer(op, value=0, data=b"", error=0):
    status = bytes([1, error, 0, 0]) if error else b"\0\0\0\0"
    body = data + status
    return slip(bytes([1, op]) + struct.pack("<HI", len(body), value) + body)


def packet(cmd, data=b""):
    body = cmd.encode() + struct.pack("<H", len(data)) + data
    return b"\x02" + body + struct.pack("<I", zlib.crc32(body))


class Board:
    def __init__(self, board, image, start, fs, chip_said, refuse):
        self.chip, self.offset = CHIPS[board]
        self.chip_said = self.chip if chip_said is None else chip_said
        self.image = image
        # the room of the console in the flash: None (no console), an old one (one bit other) or this one
        self.console = None if start == "none" else (image if start == "same" else image[:-1] + bytes([image[-1] ^ 1]))
        self.files = None if fs == "none" else ({} if fs == "empty" else {b"help.txt": FILES_HELP[0]})
        self.open_file = None
        self.refuse, self.refused = refuse, False
        self.regs = {}
        self.flash = bytearray(b"\xff" * 0x10000)
        self.begin = None       # size, blocks, block size, offset
        self.next_seq = 0
        self.synced = False
        self.in_rom = False     # the boot ROM has the port (from SYNC to the last block)
        self.rom_wanted = start == "none"   # the ESP32 writes its boot text (cbrun resets it)
        self.flashed = False
        self.reset = False
        self.seen = []

    def note(self, what):
        if not self.seen or self.seen[-1] != what:
            self.seen.append(what)

    def rom(self, frame):
        """a SLIP command of cbrun: the answer"""
        d, op, size, chk = frame[0], frame[1], *struct.unpack("<HI", frame[2:8])
        data = frame[8:]
        self.note("%02x" % op)
        if d != 0 or size != len(data):
            fail("a command with a wrong head (op %02x, %d bytes, %d said)" % (op, len(data), size))
        if op == 0x08:
            if data != b"\x07\x07\x12\x20" + b"\x55" * 32:
                fail("SYNC with wrong data")
            self.synced = self.in_rom = True
            return rom_answer(op) * 8
        if not self.synced:
            fail("command %02x before SYNC" % op)
        if op == 0x14:
            if self.chip == 0:
                return rom_answer(op, error=5)
            return rom_answer(op, data=bytes(12) + struct.pack("<II", self.chip_said, 1))
        if op == 0x0A:
            addr = struct.unpack("<I", data[:4])[0]
            base = SPI_BASE.get(self.chip)
            if addr == 0x40001000:
                value = MAGIC.get(self.chip_said, 0)
            elif addr == base:
                value = 0               # the user command is done
            elif base is not None and addr == base + (0x80 if self.chip == 0 else 0x58):
                value = JEDEC
            else:
                value = self.regs.get(addr, 0)
            return rom_answer(op, value)
        if op == 0x09:
            addr, value = struct.unpack("<II", data[:8])
            self.regs[addr] = value
            if addr == WDT_CONFIG0.get(self.chip) and value == 0xD0000102:
                self.reset = True
            return rom_answer(op)
        if op == 0x0D:
            if data != bytes(8):
                fail("SPI_ATTACH with wrong data")
            return rom_answer(op)
        if op == 0x02:
            want = 16 if self.chip == 0 else 20
            if len(data) != want:
                fail("FLASH_BEGIN with %d bytes (%d wanted for this chip)" % (len(data), want))
            self.begin = struct.unpack("<IIII", data[:16])
            if self.begin[2] != 1024 or self.begin[1] != (self.begin[0] + 1023) // 1024 or \
                    self.begin[3] != self.offset:
                fail("FLASH_BEGIN %r" % (self.begin,))
            return rom_answer(op)
        if op == 0x03:
            n, seq = struct.unpack("<II", data[:8])
            block = data[16:]
            total = 0xEF
            for x in block:
                total ^= x
            if self.begin is None or n != 1024 or len(block) != 1024 or chk != total:
                fail("FLASH_DATA %d: wrong length or checksum" % seq)
            if seq == self.refuse and not self.refused:
                self.refused = True
                return rom_answer(op, error=7)
            if seq != self.next_seq:
                fail("FLASH_DATA %d, %d wanted" % (seq, self.next_seq))
            at = seq * 1024
            self.flash[at:at + 1024] = block
            self.next_seq += 1
            if self.next_seq == self.begin[1]:
                # the last block: after the reset the new console runs
                self.flashed = True
                self.in_rom = False
                self.console = bytes(self.flash[:len(self.image)])
            return rom_answer(op)
        fail("an unknown command %02x" % op)

    def packet(self, c, data):
        """a packet for the console: the answer, None when no console runs"""
        if self.console is None or self.in_rom:
            return None
        self.note(c)
        if c == "P":
            return packet("k", b"Asmonite console 7")
        if c == "H":
            # the board: the consoles of the C3 and the S31 name theirs, the ESP32 and the S3 know no H
            names = {5: b"ESP32-C3", 32: b"ESP32-S31"}
            return packet("k", names[self.chip]) if self.chip in names else packet("e", b"Unknown packet.")
        if c == "K":
            at, count = struct.unpack("<II", data)
            if at != self.offset or count != len(self.image):
                fail("K at 0x%x for %d bytes, 0x%x and %d wanted" % (at, count, self.offset, len(self.image)))
            if self.console != self.image:
                self.rom_wanted = True
            return packet("k", struct.pack("<I", zlib.crc32(self.console)))
        if c == "F":
            if self.files is None:
                return packet("e", NO_FS)
            used = sum((len(v) + 4095) // 4096 * 4096 for v in self.files.values())
            return packet("f", struct.pack("<III", len(self.files), used, FS_BYTES - used) + bytes(20))
        if c == "M":
            self.files = {}
            return packet("k")
        if c == "L":
            return packet("l", b"".join(k.ljust(20, b"\0") + struct.pack("<II", len(v), zlib.crc32(v))
                                        for k, v in self.files.items()))
        if c == "O":
            length, crc = struct.unpack("<II", data[20:28])
            self.open_file = [data[:20].rstrip(b"\0"), crc, bytearray(length)]
            return packet("k")
        if c == "W":
            at = struct.unpack("<I", data[:4])[0]
            self.open_file[2][at:at + len(data) - 4] = data[4:]
            return packet("k")
        if c == "C":
            if zlib.crc32(bytes(self.open_file[2])) != self.open_file[1]:
                return packet("e", b"the CRC of the file")
            self.files[self.open_file[0]] = bytes(self.open_file[2])
            return packet("k")
        fail("an unknown packet " + c)


FILES_HELP = [b""]


def option(args, name, default):
    if name not in args:
        return default
    i = args.index(name)
    value = args[i + 1]
    del args[i:i + 2]
    return value


def main():
    args = sys.argv[1:]
    refuse = int(option(args, "--refuse", "-1"))
    chip_said = option(args, "--chip", None)
    start = option(args, "--console", "none")
    fs = option(args, "--fs", "empty")
    force = "--force" in args
    if force:
        args.remove("--force")
    if len(args) != 3 or args[1] not in CHIPS or start not in ("none", "old", "same") or \
            fs not in ("none", "empty", "help"):
        raise SystemExit(__doc__)
    cbrun, board_name, folder = args
    with open(os.path.join(folder, board_name + ".img"), "rb") as f:
        image = f.read()
    with open(os.path.join(folder, board_name + ".help"), "rb") as f:
        FILES_HELP[0] = f.read()
    board = Board(board_name, image, start, fs, None if chip_said is None else int(chip_said), refuse)

    master, slave = pty.openpty()
    tty.setraw(slave)
    port = os.ttyname(slave)
    proc = subprocess.Popen([cbrun, "prepare", port, board_name, folder] + (["--force"] if force else []),
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    boots, last_boot = 0, 0.0
    out, buf = b"", b""
    end = time.time() + 60
    try:
        while time.time() < end:
            if board.chip == 0 and board.rom_wanted and not board.synced and time.time() - last_boot > 0.25:
                os.write(master, BOOT_FLASH if boots < 2 else BOOT_DOWNLOAD)
                boots += 1
                last_boot = time.time()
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
                if buf[0] == 0xC0:              # a SLIP frame: the boot ROM
                    b = buf.find(b"\xc0", 1)
                    if b < 0:
                        break
                    frame = unslip(buf[1:b])
                    buf = buf[b + 1:]               # (its end mark too: cbrun sends both marks)
                    if len(frame) >= 8:
                        os.write(master, board.rom(frame))
                elif buf[0] == 0x02:            # a packet: the console
                    if len(buf) < 4:
                        break
                    n = buf[2] | (buf[3] << 8)
                    if len(buf) < 8 + n:
                        break
                    c, data, crc = chr(buf[1]), buf[4:4 + n], struct.unpack("<I", buf[4 + n:8 + n])[0]
                    buf = buf[8 + n:]
                    if crc != zlib.crc32(bytes([ord(c)]) + struct.pack("<H", n) + data):
                        fail("a packet %s with a wrong CRC" % c)
                    reply = board.packet(c, data)
                    if reply is not None:
                        os.write(master, reply)
                else:
                    buf = buf[1:]               # Ctrl+C, what is between
        proc.wait(timeout=5)
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
        os.close(master)
        os.close(slave)
    check(board, proc.returncode, out.decode("latin-1").strip(), start, fs, force, boots)


def check(board, code, text, start, fs, force, boots):
    last = text.splitlines()[-1].strip() if text else ""
    if board.chip_said != board.chip:
        if code != 1 or "is no" not in text:
            fail("cbrun went on with a wrong chip: " + text)
        print("OK: %s refused the chip %d: %s" % (BOARD_NAMES[board.chip], board.chip_said, last))
        return
    if code != 0:
        fail("cbrun ended with %s: %s" % (code, text))
    want_flash = start != "same" or force
    if board.flashed != want_flash:
        fail("the console was %swritten: %s" % ("" if board.flashed else "not ", text))
    if want_flash:
        if board.flash[:len(board.image)] != board.image or board.next_seq != board.begin[1]:
            fail("the flash is not the image: " + text)
        if board.chip != 0 and not board.reset:
            fail("no reset over the RTC watchdog at the end")
    if board.console != board.image:
        fail("the console on the board is not the image")
    if board.files is None or board.files.get(b"help.txt") != FILES_HELP[0]:
        fail("help.txt on the board is not the one of the folder: " + text)
    if ("M" in board.seen) != (fs == "none"):
        fail("a file system made: %s, for --fs %s" % ("M" in board.seen, fs))
    if ("O" in board.seen) != (fs != "help"):
        fail("help.txt written: %s, for --fs %s" % ("O" in board.seen, fs))
    if board.refuse >= 0 and want_flash and "went twice" not in text:
        fail("the refused block was not said")
    print("OK: %s, console %s, fs %s%s%s: %s%s" % (
        BOARD_NAMES[board.chip], start, fs, " --force" if force else "",
        ", refused block %d" % board.refuse if board.refuse >= 0 else "", " ".join(board.seen),
        ", ESP32 after %d boot texts" % boots if board.chip == 0 and want_flash else ""))


BOARD_NAMES = {c[0]: name for name, c in CHIPS.items()}

if __name__ == "__main__":
    main()
