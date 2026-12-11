"""The examples of cBelle (examples/<folder>/*.c) on every back end: each one with lines
"// expect-output: text" is translated and run, and its lines of output must be these texts in this order.

    python tests/examples_check.py [name ...] [--quick]

common/   with gcc in WSL and the console of examples/gcc (the yardstick: real C), for Windows x86 and x64 (run here), Linux x64 (run in WSL), Windows on ARM64 (a64_emu.py), the Pico
          (pico_emu.py), the ESP32 (esp32_emu.py) and the ESP32-C3 (riscv_emu.py): every back end once
windows/  for Windows x86 and x64
linux/    for Linux x64 (in WSL)
dll/      for Windows x86 and x64: a file with #pragma dll first, into <name>.dll, then the programs that call it
          (each target in a folder of its own, the DLL next to its callers)
--quick: Windows x86 only. A name: only the examples of that name. Exit code 0 when all say what they should.
"""
import os
import re
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))     # the folder of cbelle.c
CBELLE = os.path.join(HERE, "bin", "cbelle.exe")
LIB = os.path.join(HERE, "lib")
OUT = os.path.join(tempfile.gettempdir(), "cbelle_examples")
STEPS = "400000000"


def wsl_path(p):
    p = os.path.abspath(p).replace("\\", "/")
    return "/mnt/" + p[0].lower() + p[2:]


def lib_args(target):
    if target.startswith("windows"):
        return ["-I", os.path.join(LIB, "windows"), "-I", LIB]
    if target.startswith("linux"):
        return ["-I", os.path.join(LIB, "linux"), "-I", LIB]
    return ["-I", os.path.join(LIB, target), "-I", LIB]


def gcc_build(src, prog):
    """src translated by gcc in WSL with the console of examples/gcc: '' or the message"""
    r = subprocess.run(["wsl.exe", "-e", "gcc", "-funsigned-char", "-fwrapv", "-w", "-I",
                        wsl_path(os.path.join(HERE, "examples", "gcc")), "-o", wsl_path(prog), wsl_path(src)],
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return "" if r.returncode == 0 else r.stdout.decode("latin-1").strip()


def run(target, prog):
    """the output (text) and exit code of prog on target"""
    if target == "gcc":
        cmd = ["wsl.exe", "-e", wsl_path(prog)]
    elif target in ("windows-x86", "windows-x64"):
        cmd = [prog]
    elif target == "linux-x64":
        cmd = ["wsl.exe", "-e", wsl_path(prog)]
    elif target == "windows-arm64":
        cmd = [sys.executable, os.path.join(HERE, "tools", "a64_emu.py"), prog, "--steps", STEPS]
    elif target == "pico":
        cmd = [sys.executable, os.path.join(HERE, "tools", "pico_emu.py"), prog, "--steps", STEPS]
    elif target == "esp32":
        cmd = [sys.executable, os.path.join(HERE, "tools", "esp32_emu.py"), prog, "--steps", STEPS]
    elif target == "esp32c3":
        cmd = [sys.executable, os.path.join(HERE, "tools", "riscv_emu.py"), prog, "--steps", STEPS]
    else:
        raise SystemExit("no way to run " + target)
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, cwd=OUT, timeout=900)
    return r.stdout.decode("latin-1"), r.returncode


def main():
    args = sys.argv[1:]
    quick = "--quick" in args
    names = [a for a in args if not a.startswith("--")]
    os.makedirs(OUT, exist_ok=True)
    plan = {"common": ["windows-x86", "gcc", "windows-x64", "linux-x64", "windows-arm64", "pico", "esp32", "esp32c3"],
            "windows": ["windows-x86", "windows-x64"], "linux": ["linux-x64"], "dll": ["windows-x86", "windows-x64"]}
    failed = total = 0
    for folder in sorted(plan):
        d = os.path.join(HERE, "examples", folder)
        if not os.path.isdir(d):
            continue
        def is_dll(name):
            return re.search(r"^#pragma dll", open(os.path.join(d, name), encoding="latin-1").read(), re.M)
        for name in sorted(os.listdir(d), key=lambda n: (not n.endswith(".c") or not is_dll(n), n)):
            if not name.endswith(".c") or (names and name[:-2] not in names and not is_dll(name)):
                continue
            src = os.path.join(d, name)
            text = open(src, encoding="latin-1").read()
            want = [m.group(1) for m in re.finditer(r"^// expect-output: ?(.*)$", text, re.M)]
            targets = plan[folder][:1] if quick else plan[folder]
            for t in targets:
                total += 1
                prog = os.path.join(OUT, "%s_%s" % (name[:-2], t)) + (".exe" if t.startswith("windows") else "")
                if folder == "dll":
                    os.makedirs(os.path.join(OUT, "dll_" + t), exist_ok=True)
                    prog = os.path.join(OUT, "dll_" + t, name[:-2] + (".dll" if is_dll(name) else ".exe"))
                t0 = time.time()
                if t == "gcc":
                    msg = gcc_build(src, prog)
                else:
                    r = subprocess.run([CBELLE, src, prog, "--map", prog + ".map", "--target", t] + lib_args(t),
                                       stdout=subprocess.PIPE,
                                       stderr=subprocess.STDOUT)
                    msg = "" if r.returncode == 0 else r.stdout.decode("latin-1").strip() or "exit %d" % r.returncode
                if msg:
                    failed += 1
                    print("FAIL %-12s %-14s does not translate: %s" % (name, t, msg))
                    continue
                if not want:
                    print("ok   %-12s %-14s translated (no expect-output)" % (name, t))
                    continue
                out, code = run(t, prog)
                got = [l.rstrip("\r") for l in out.split("\n")]
                while got and got[-1] == "":
                    got.pop()
                if [g.rstrip() for g in got] != [w.rstrip() for w in want]:
                    failed += 1
                    print("FAIL %-12s %-14s exit %d, output:" % (name, t, code))
                    for l in got[:12]:
                        print("       | " + l)
                else:
                    print("ok   %-12s %-14s %.1f s" % (name, t, time.time() - t0))
    print("%d runs, %d failed" % (total, failed))
    sys.exit(1 if failed else 0)


main()
