#!/bin/sh
# Builds cbelle from its source with another C compiler, then lets it translate itself until the bytes stay the same.
# It ends with "OK" and exit code 0, or stops at the first step that fails.
#
#   sh bootstrap/bootstrap.sh [compiler]      the C compiler: gcc, clang, tcc ... (default: cc)
#
# A  the C compiler builds cbelle.c with bootstrap/boot.c (the nine functions of kernel32.dll that cbelle.c uses, over the C
#    library): cbelle_a, a program of this system.
# B  cbelle_a translates cbelle.c for this system (Linux on x64, x86, ARM64 or ARM: an ELF; macOS on Intel: a Mach-O
#    for x64, on Apple Silicon one for arm64, signed with codesign -s - to run): cbelle, made by cbelle.
# C  cbelle translates itself again: the same bytes as B (the fixed point; the files without the signature); for Linux
#    x64 and macOS also the bytes of the delivered bin/cbelle-<target>.
# D  cbelle_a and cbelle translate cbelle.c for Windows x86: both are the delivered bin/cbelle.exe and its map.
# On a system without a target of cbelle B and C are left out; D shows that the compiler is right there too.
# The new cbelle stays in bootstrap/cbelle_new (on Apple Silicon signed).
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
    Darwin/arm64) TARGET=macos-arm64 ;;
esac
# a kernel of 64 bits under a system of 32 bits (Raspberry Pi OS 32-bit on a Pi 4 or 5): uname names the kernel, the
# programs and the libc are those of 32 bits
if [ "$(uname -s)" = Linux ] && [ "$(getconf LONG_BIT 2> /dev/null)" = 32 ]; then
    case "$TARGET" in
        linux-arm64) TARGET=linux-arm ;;
        linux-x64) TARGET=linux-x86 ;;
    esac
fi

if [ -n "$TARGET" ]; then
    echo "B. cbelle_a translates cbelle.c for $TARGET: cbelle"
    "$T/cbelle_a" cbelle.c "$T/cbelle" --target $TARGET
    chmod +x "$T/cbelle"
    # macOS on Apple Silicon starts a program only signed: the one that runs is a signed copy
    cp "$T/cbelle" "$T/cbelle_run"
    if [ "$TARGET" = "macos-arm64" ]; then codesign -f -s - -i cbelle "$T/cbelle_run" 2> /dev/null; fi
    echo "C. cbelle translates itself: the same bytes"
    "$T/cbelle_run" cbelle.c "$T/cbelle_c" --target $TARGET
    cmp "$T/cbelle" "$T/cbelle_c"
    # the repository delivers cbelle for Linux x64 and macOS in bin/ (unsigned): it is this one
    if [ -f "bin/cbelle-$TARGET" ]; then cmp "bin/cbelle-$TARGET" "$T/cbelle"; fi
else
    echo "B, C: $(uname -s) on $(uname -m) is no target of cbelle (a Windows program is made below)"
fi

echo "D. cbelle.c for Windows x86: the delivered cbelle.exe and cbelle.map"
"$T/cbelle_a" cbelle.c "$T/a.exe" --map "$T/a.map"
cmp bin/cbelle.exe "$T/a.exe"
cmp bin/cbelle.map "$T/a.map"
if [ -n "$TARGET" ]; then
    "$T/cbelle_run" cbelle.c "$T/c.exe" --map "$T/c.map"
    cmp bin/cbelle.exe "$T/c.exe"
    cmp bin/cbelle.map "$T/c.map"
    cp "$T/cbelle_run" bootstrap/cbelle_new
    echo "OK: bootstrap/cbelle_new is cbelle for $TARGET, built from the source with $CC"
else
    echo "OK"
fi
