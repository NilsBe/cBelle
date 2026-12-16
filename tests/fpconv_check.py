"""Checks fpconv.c (floating literals into the bits of a double and a float) against strtod/strtof of glibc.

    python tests/fpconv_check.py [count] [seed]       (from the folder cBelle, on Windows with WSL and its gcc)

Generates the literals with fpconv_gen.py, translates fpconv_test.c with bin/cbelle.exe (windows-x86) and runs it,
builds the same output with gcc in WSL (strtod, strtof) and compares line by line. Exit code 0 if every line matches.
"""
import os
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
CBELLE = os.path.dirname(HERE)

REF_C = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
int main(void) {
    static char line[1 << 16];
    while (fgets(line, sizeof line, stdin)) {
        size_t n = strcspn(line, "\r\n");
        line[n] = 0;
        if (n == 0) continue;
        double d = strtod(line, NULL);
        float f = strtof(line, NULL);
        uint64_t u;
        uint32_t v;
        memcpy(&u, &d, 8);
        memcpy(&v, &f, 4);
        printf("%s %016llx %08x\n", line, (unsigned long long)u, v);
    }
    return 0;
}
"""


def wsl_path(p):
    p = os.path.abspath(p).replace("\\", "/")
    return "/mnt/" + p[0].lower() + p[2:]


def main():
    args = sys.argv[1:]
    tmp = tempfile.mkdtemp(prefix="fpconv_")
    lits = os.path.join(tmp, "literals.txt")
    with open(lits, "wb") as f:
        f.write(subprocess.check_output([sys.executable, os.path.join(HERE, "fpconv_gen.py")] + args))
    exe = os.path.join(tmp, "fpconv_test.exe")
    subprocess.check_call([os.path.join(CBELLE, "bin", "cbelle.exe"), os.path.join(HERE, "fpconv_test.c"), exe,
                           "-I", os.path.join(CBELLE, "lib")])
    with open(os.path.join(tmp, "ref.c"), "w") as f:
        f.write(REF_C)
    env = dict(os.environ, MSYS_NO_PATHCONV="1")
    subprocess.check_call(["wsl", "bash", "-c", "gcc -O2 -o '%s/ref' '%s/ref.c'" % (wsl_path(tmp), wsl_path(tmp))],
                          env=env)
    with open(lits, "rb") as f:
        t = time.time()
        mine = subprocess.run([exe], stdin=f, stdout=subprocess.PIPE, check=True).stdout
        took = time.time() - t
    # the redirection inside WSL: a pipe from Windows into wsl.exe can hang
    ref = subprocess.run(["wsl", "bash", "-c", "'%s/ref' < '%s'" % (wsl_path(tmp), wsl_path(lits))],
                         stdout=subprocess.PIPE, env=env, check=True).stdout
    mine = mine.decode().replace("\r\n", "\n").splitlines()
    ref = ref.decode().replace("\r\n", "\n").splitlines()
    bad = 0
    if len(mine) != len(ref):
        print("line counts differ: %d (cbelle) vs %d (gcc)" % (len(mine), len(ref)))
        bad += 1
    for a, b in zip(mine, ref):
        if a != b:
            bad += 1
            if bad <= 20:
                print("cbelle: %s\ngcc:    %s" % (a[-200:], b[-200:]))
    print("%d literals, %d differ; cbelle build %.2f s for all (both precisions)" % (len(ref), bad, took))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
