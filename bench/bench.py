"""The speed matrix of cBelle against gcc, clang and tcc, on Linux x64 (WSL, or any Linux with them; clang is
left out where it is not there).

    python3 bench.py [--runs N]

1. cbelle for linux-x64, made by cbelle itself (gcc builds cbelle.c with boot.c once, that one translates cbelle.c
   for linux-x64: the ELF that is timed).
2. Each program of this folder (*.c) with cbelle, gcc -O0, gcc -O2, clang -O0, clang -O2 and tcc: the time to
   compile, the size of the program, its run time (the best of N runs); all of them must print the same.
3. cbelle.c itself, the largest program at hand, compiled by each into a program: the time and the size of the
   cbelle it makes; and the size of each compiler with what it needs to make a program (gcc: cc1, as, ld; clang:
   its libraries of LLVM and ld).
Prints the tables in Markdown.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(HERE)
LIB = os.path.join(TOP, "lib")
RUNS = int(sys.argv[sys.argv.index("--runs") + 1]) if "--runs" in sys.argv else 5
T = tempfile.mkdtemp(prefix="cbelle_bench_")


def sh(cmd, cwd=None):
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, cwd=cwd)
    if r.returncode != 0:
        raise SystemExit("failed: %s\n%s" % (" ".join(cmd), r.stdout.decode("latin-1")))
    return r.stdout.decode("latin-1")


def best(cmd, runs):
    """the shortest time of cmd in seconds, and its output"""
    times, out = [], ""
    for _ in range(runs):
        t = time.perf_counter()
        out = sh(cmd)
        times.append(time.perf_counter() - t)
    return min(times), out


def version(cmd):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT).stdout.decode().split("\n")[0]


# 1. cbelle for linux-x64, by cbelle
def build_cbelle(cc, opts, out):
    """cbelle.c (its main renamed) and boot.c (the system part, with the real main) by the compiler cc into out"""
    sh([cc] + opts + ["-funsigned-char", "-w", "-Dmain=cbelle_main", "-c", "-o", out + "_c.o", TOP + "/cbelle.c"])
    sh([cc] + opts + ["-w", "-c", "-o", out + "_b.o", TOP + "/bootstrap/boot.c"])
    sh([cc, "-o", out, out + "_c.o", out + "_b.o"])


build_cbelle("gcc", ["-O2", "-fwrapv"], T + "/cbelle_a")
sh([T + "/cbelle_a", TOP + "/cbelle.c", T + "/cbelle", "--target", "linux-x64"])
CBELLE = T + "/cbelle"
os.chmod(CBELLE, 0o755)     # (cbelle writes the file without the right to run it)

COMPILERS = [
    ("cbelle", lambda src, out: [CBELLE, src, out, "--target", "linux-x64", "-I", LIB]),
    ("gcc -O0", lambda src, out: ["gcc", "-O0", "-funsigned-char", "-fwrapv", "-w", "-I", LIB, "-o", out, src]),
    ("gcc -O2", lambda src, out: ["gcc", "-O2", "-funsigned-char", "-fwrapv", "-w", "-I", LIB, "-o", out, src]),
    ("tcc", lambda src, out: ["tcc", "-funsigned-char", "-w", "-I", LIB, "-o", out, src]),
]
CLANG = shutil.which("clang") is not None
if CLANG:
    COMPILERS[3:3] = [
        ("clang -O0", lambda src, out: ["clang", "-O0", "-funsigned-char", "-fwrapv", "-w", "-I", LIB, "-o", out,
                                        src]),
        ("clang -O2", lambda src, out: ["clang", "-O2", "-funsigned-char", "-fwrapv", "-w", "-I", LIB, "-o", out,
                                        src]),
    ]

programs = sorted(f[:-2] for f in os.listdir(HERE) if f.endswith(".c"))
run_t, size, comp_t = {}, {}, {}
for p in programs:
    src = os.path.join(HERE, p + ".c")
    outputs = set()
    for name, cmd in COMPILERS:
        out = "%s/%s_%s" % (T, p, name.replace(" ", "").replace("-", ""))
        comp_t[p, name], _ = best(cmd(src, out), 3)
        os.chmod(out, 0o755)
        size[p, name] = os.path.getsize(out)
        run_t[p, name], text = best([out], RUNS)
        outputs.add(text)
    if len(outputs) != 1:
        raise SystemExit("%s: the compilers' programs print different things: %r" % (p, outputs))
    print("%s: %s" % (p, outputs.pop().strip()), file=sys.stderr)

# 3. cbelle.c compiled into a program by each
big, big_size = {}, {}
big["cbelle"], _ = best([CBELLE, TOP + "/cbelle.c", T + "/big_cbelle", "--target", "linux-x64"], 5)
big_size["cbelle"] = os.path.getsize(T + "/big_cbelle")


def timed_build(name, cc, opts, runs):
    times = []
    for _ in range(runs):
        t = time.perf_counter()
        build_cbelle(cc, opts, T + "/big")
        times.append(time.perf_counter() - t)
    big[name] = min(times)
    big_size[name] = os.path.getsize(T + "/big")


timed_build("gcc -O0", "gcc", ["-O0", "-fwrapv"], 3)
timed_build("gcc -O2", "gcc", ["-O2", "-fwrapv"], 3)
if CLANG:
    timed_build("clang -O0", "clang", ["-O0", "-fwrapv"], 3)
    timed_build("clang -O2", "clang", ["-O2", "-fwrapv"], 3)
timed_build("tcc", "tcc", [], 5)


def real(path):
    return os.path.realpath(path)


def files_of(name):
    """the files a compiler needs to make a program: the program itself and what it calls or loads"""
    if name == "cbelle":
        return [CBELLE]
    if name == "tcc":
        return [shutil.which("tcc")]
    ld = real(shutil.which("ld"))
    if name == "gcc":
        return [shutil.which("gcc")] + [sh(["gcc", "-print-prog-name=" + t]).strip() for t in ("cc1", "collect2")] + \
            [real(shutil.which("as")), ld]
    exe = real(shutil.which("clang"))
    libs = [ln.split("=>")[1].split()[0] for ln in sh(["ldd", exe]).splitlines()
            if "=>" in ln and ("LLVM" in ln or "clang" in ln)]
    return [exe] + libs + [ld]


def tool_size(name):
    return sum(os.path.getsize(real(f)) for f in set(real(f) for f in files_of(name)))


TOOLS = ["cbelle", "tcc", "gcc"] + (["clang"] if CLANG else [])
tool = {n: tool_size(n) for n in TOOLS}

names = [n for n, _ in COMPILERS]
lines = open(TOP + "/cbelle.c", encoding="latin-1").read().count("\n")
print("Measured with %s, %s, %s and %s on Linux x64; the best of %d runs." % (
    "cbelle (linux-x64, made by itself)", version(["gcc", "--version"]),
    version(["clang", "--version"]) if CLANG else "no clang", version(["tcc", "-v"]), RUNS))
print()
print("Run time in ms (smaller is faster):")
print()
print("| program | " + " | ".join(names) + " |")
print("|---|" + "---:|" * len(names))
for p in programs:
    print("| %s | " % p + " | ".join("%.0f" % (1000 * run_t[p, n]) for n in names) + " |")
print()
print("Size of the program in bytes:")
print()
print("| program | " + " | ".join(names) + " |")
print("|---|" + "---:|" * len(names))
for p in programs:
    print("| %s | " % p + " | ".join("%d" % size[p, n] for n in names) + " |")
print()
print("Compile time in ms, from the source to the program:")
print()
print("| source | " + " | ".join(names) + " |")
print("|---|" + "---:|" * len(names))
for p in programs:
    print("| %s.c | " % p + " | ".join("%.0f" % (1000 * comp_t[p, n]) for n in names) + " |")
print("| cbelle.c (%d lines) | " % lines + " | ".join("%.0f" % (1000 * big[n]) for n in names) + " |")
print()
print("cbelle.c (%d lines) into a program: the time, the size of the cbelle it makes, and the size of the compiler"
      " with what it needs to make a program (gcc: cc1, collect2, as, ld; clang: its libraries of LLVM, ld):"
      % lines)
print()
print("| compiler | time | the program | the compiler |")
print("|---|---:|---:|---:|")
for n in names:
    print("| %s | %.0f ms | %d KB | %s |" % (n, 1000 * big[n], (big_size[n] + 512) // 1024,
                                          "%.1f MB" % (tool[n.split()[0]] / 1e6) if tool[n.split()[0]] >= 1e6
                                          else "%d KB" % ((tool[n.split()[0]] + 512) // 1024)))
shutil.rmtree(T)
