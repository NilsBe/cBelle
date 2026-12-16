#!/usr/bin/env python
r"""The K&R test set: for each section of Kernighan and Ritchie, The C Programming Language (2nd edition), a small
program of its own that uses the same means as the programs of the book (not their text). Each one is translated by
gcc (in WSL, the reference) and by cbelle for windows-x86, linux-x64 (run in WSL) and wasm32-wasi (run in node), and
the output and exit code are compared.

    python tests\kr\kr_run.py --gcc [names]       the reference: <name>.out from gcc (in WSL)
    python tests\kr\kr_run.py [--targets t,t] [--cbelle exe] [names]   compare (names: kr_1_2 or all)

Beside <name>.c: <name>.in (its standard input, else none), <name>.args (its arguments, one line), <name>.out (what
gcc wrote, the last line "[exit N]"). The programs run in this folder (a file they open lies here). A program a
target does not translate shows cbelle's message: the gaps of cBelle against the book.
Exit code: 0 when every program gives the output of gcc on every target.
"""

import concurrent.futures
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))              # the folder of cbelle.c
TARGETS = ["windows-x86", "linux-x64", "wasm"]


def wsl_path(p):
    p = os.path.abspath(p).replace("\\", "/")
    return "/mnt/" + p[0].lower() + p[2:]


def programs(names):
    all_ = sorted(f[:-2] for f in os.listdir(HERE) if f.endswith(".c"))
    if not names:
        return all_
    return [n for n in all_ if any(n == x or n.startswith(x + "_") for x in names)]


def side(name, ext):
    p = os.path.join(HERE, name + ext)
    if not os.path.exists(p):
        return None
    with open(p, "rb") as f:
        return f.read()


def run(cmd, stdin, cwd=HERE, timeout=30):
    try:
        r = subprocess.run(cmd, input=stdin or b"", capture_output=True, cwd=cwd, timeout=timeout)
    except subprocess.TimeoutExpired:
        return None, "timeout"
    text = r.stdout.decode("latin-1").replace("\r\n", "\n")
    return text + "[exit %d]\n" % r.returncode, r.stderr.decode("latin-1")


def args_of(name):
    a = side(name, ".args")
    return a.decode().split() if a else []


def gcc_reference(name, tmp):
    exe = os.path.join(tmp, name)
    src = wsl_path(os.path.join(HERE, name + ".c"))
    r = subprocess.run(["wsl", "gcc", "-w", "-o", wsl_path(exe), src, "-lm"], capture_output=True)
    if r.returncode != 0:
        return "gcc: " + r.stderr.decode("latin-1")
    out, err = run(["wsl", "--cd", wsl_path(HERE), wsl_path(exe)] + args_of(name), side(name, ".in"))
    if out is None:
        return "gcc program: " + err
    with open(os.path.join(HERE, name + ".out"), "w", newline="\n", encoding="latin-1") as f:
        f.write(out)
    return None


def compile_cbelle(cbelle, name, target, tmp):
    src = os.path.join(HERE, name + ".c")
    lib = os.path.join(ROOT, "lib")
    if target == "windows-x86":
        out = os.path.join(tmp, name + ".exe")
        cmd = [cbelle, src, out, "-I", lib]
    elif target == "linux-x64":
        out = os.path.join(tmp, name + ".lx64")
        cmd = [cbelle, src, out, "--target", "linux-x64", "-I", os.path.join(lib, "linux"), "-I", lib]
    else:
        out = os.path.join(tmp, name + ".wasm")
        cmd = [cbelle, src, out, "--target", "wasm32-wasi", "-I", os.path.join(lib, "wasi"), "-I", lib]
    r = subprocess.run(cmd, capture_output=True, cwd=ROOT)
    msg = (r.stdout + r.stderr).decode("latin-1").strip()
    if r.returncode != 0:
        return None, msg.splitlines()[-1] if msg else "exit %d" % r.returncode
    return out, None


def check(cbelle, name, target, tmp):
    want = side(name, ".out")
    if want is None:
        return "no .out (--gcc first)"
    exe, msg = compile_cbelle(cbelle, name, target, tmp)
    if exe is None:
        return "TRANSLATE: " + msg.replace(os.path.join(HERE, ""), "")
    args = args_of(name)
    if target == "windows-x86":
        cmd = [exe] + args
    elif target == "linux-x64":
        cmd = ["wsl", "--cd", wsl_path(HERE), wsl_path(exe)] + args
    else:
        cmd = ["node", os.path.join(ROOT, "tests", "wasm_run.mjs"), os.path.relpath(exe, HERE)] + args
    got, err = run(cmd, side(name, ".in"))
    if got is None:
        return "RUN: " + err
    if got != want.decode("latin-1"):
        g, w = got.splitlines(), want.decode("latin-1").splitlines()
        for i in range(max(len(g), len(w))):
            a = g[i] if i < len(g) else "<none>"
            b = w[i] if i < len(w) else "<none>"
            if a != b:
                return "DIFFERS line %d: %r, gcc %r" % (i + 1, a[:60], b[:60])
    return "ok"


def main():
    argv = sys.argv[1:]
    gcc = "--gcc" in argv
    argv = [a for a in argv if a != "--gcc"]
    targets, cbelle = TARGETS, os.path.join(ROOT, "bin", "cbelle.exe")
    while argv and argv[0].startswith("--"):
        if argv[0] == "--targets":
            targets = argv[1].split(",")
        elif argv[0] == "--cbelle":
            cbelle = os.path.abspath(argv[1])
        argv = argv[2:]
    names = programs(argv)
    tmp = tempfile.mkdtemp(prefix="kr_")
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        if gcc:
            for n, e in zip(names, pool.map(lambda n: gcc_reference(n, tmp), names)):
                print("%-28s %s" % (n, e or "gcc ok"))
                bad += e is not None
            return 1 if bad else 0
        # the targets of one program one after the other: some write a file of their own name in this folder
        jobs = {n: pool.submit(lambda n: [(t, check(cbelle, n, t, tmp)) for t in targets], n) for n in names}
        for n in names:
            res = jobs[n].result()
            if all(r == "ok" for t, r in res):
                print("%-28s ok" % n)
            else:
                bad += 1
                print("%-28s" % n)
                for t, r in res:
                    print("    %-12s %s" % (t, r))
    print("%d programs, %d with a difference" % (len(names), bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
