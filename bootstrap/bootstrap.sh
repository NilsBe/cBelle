#!/bin/sh
# Builds cbelle from its source with another C compiler, then lets it translate itself until the bytes stay the same.
# It ends with "OK" and exit code 0, or stops at the first step that fails.
#
#   sh bootstrap/bootstrap.sh [compiler]      the C compiler: gcc, clang, tcc ... (default: cc)
#
# A  the C compiler builds cbelle.c with bootstrap/boot.c (the nine functions of kernel32.dll that cbelle.c uses, over the C
#    library): cbelle_a, a program of this system.
# B  cbelle_a translates cbelle.c for this system (Linux on x64, x86, ARM64 or ARM: an ELF; macOS on Intel, or on
#    Apple Silicon with Rosetta 2: a Mach-O for x64): cbelle, made by cbelle.
# C  cbelle translates itself again: the same bytes as B (the fixed point).
# D  cbelle_a and cbelle translate cbelle.c for Windows x86: both are the delivered bin/cbelle.exe and its map.
# On a system without a target of cbelle (macOS on Apple Silicon without Rosetta) B and C are left out; D shows that
# the compiler is right there too.
# The new cbelle stays in bootstrap/cbelle_new.
set -e
cd "$(dirname "$0")/.."
CC=${1:-${CC:-cc}}
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

# char is unsigned in cbelle (-funsigned-char), and int arithmetic wraps around (-fwrapv, where the compiler knows it)
FLAGS="-funsigned-char"
if echo "int main(void) { return 0; }" | $CC -fwrapv -x c -o "$T/probe" - 2> /dev/null; then
    FLAGS="$FLAGS -fwrapv"
fi

echo "A. $CC builds cbelle.c with bootstrap/boot.c ($FLAGS)"
$CC $FLAGS -Dmain=cbelle_main -c cbelle.c -o "$T/cbelle.o"
$CC -c bootstrap/boot.c -o "$T/boot.o"
$CC -o "$T/cbelle_a" "$T/cbelle.o" "$T/boot.o"

TARGET=
case "$(uname -s)/$(uname -m)" in
    Linux/x86_64) TARGET=linux-x64 ;;
    Linux/i?86) TARGET=linux-x86 ;;
    Linux/aarch64 | Linux/arm64) TARGET=linux-arm64 ;;
    Linux/armv7* | Linux/armv6*) TARGET=linux-arm ;;
    Darwin/x86_64) TARGET=macos-x64 ;;
esac
# a Mac with Apple Silicon runs the programs for macos-x64 under Rosetta 2 (if it is installed)
if [ "$(uname -s)/$(uname -m)" = "Darwin/arm64" ] && arch -x86_64 /usr/bin/true 2> /dev/null; then
    TARGET=macos-x64
fi

if [ -n "$TARGET" ]; then
    echo "B. cbelle_a translates cbelle.c for $TARGET: cbelle"
    "$T/cbelle_a" cbelle.c "$T/cbelle" --target $TARGET
    chmod +x "$T/cbelle"
    echo "C. cbelle translates itself: the same bytes"
    "$T/cbelle" cbelle.c "$T/cbelle_c" --target $TARGET
    cmp "$T/cbelle" "$T/cbelle_c"
else
    echo "B, C: $(uname -s) on $(uname -m) is no target of cbelle (a Windows program is made below)"
fi

echo "D. cbelle.c for Windows x86: the delivered cbelle.exe and cbelle.map"
"$T/cbelle_a" cbelle.c "$T/a.exe" --map "$T/a.map"
cmp bin/cbelle.exe "$T/a.exe"
cmp bin/cbelle.map "$T/a.map"
if [ -n "$TARGET" ]; then
    "$T/cbelle" cbelle.c "$T/c.exe" --map "$T/c.map"
    cmp bin/cbelle.exe "$T/c.exe"
    cmp bin/cbelle.map "$T/c.map"
    cp "$T/cbelle" bootstrap/cbelle_new
    echo "OK: bootstrap/cbelle_new is cbelle for $TARGET, built from the source with $CC"
else
    echo "OK"
fi
