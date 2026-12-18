#!/bin/sh
# The whole check of cbelle on a system with gcc (Linux, macOS, WSL): bootstrap, fixed point, test program.
# It ends with "OK" and exit code 0, or stops at the first step that fails.
set -e
cd "$(dirname "$0")/.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
# the examples hello, args, runs: those of Asmonite (../examples) inside its repository, else those of this one
EX=../examples
[ -d "$EX/common" ] || EX=examples

echo "1. cbelle.c is C: gcc translates it without a warning"
gcc -std=c99 -pedantic -Wall -Wextra -Werror -funsigned-char -fwrapv -Dmain=cbelle_main -c cbelle.c -o "$T/cbelle.o"
# the part of the system over the libc too (the one of cbelle for Linux: there a pointer has 32 bits, so -m32, where
# this gcc knows it)
if gcc -m32 -fsyntax-only -x c /dev/null 2> /dev/null; then
    gcc -m32 -std=c99 -pedantic -Wall -Wextra -Werror -funsigned-char -fwrapv -D__CBELLE__ -fsyntax-only cbelle.c
    # and the one of macOS (cbelle --target macos-x64 takes the branches of __APPLE__)
    gcc -m32 -std=c99 -pedantic -Wall -Wextra -Werror -funsigned-char -fwrapv -D__CBELLE__ -D__APPLE__ -U__linux__ \
        -fsyntax-only cbelle.c
    # and the one of macOS on Apple Silicon (macos-arm64: __APPLE__, __aarch64__ and __arm64__)
    gcc -m32 -std=c99 -pedantic -Wall -Wextra -Werror -funsigned-char -fwrapv -D__CBELLE__ -D__APPLE__ -U__linux__ \
        -D__aarch64__ -D__arm64__ -fsyntax-only cbelle.c
fi
gcc -c bootstrap/boot.c -o "$T/boot.o"
gcc -o "$T/cbelle_a" "$T/cbelle.o" "$T/boot.o"
gcc -O2 -o "$T/x86emu" tools/x86emu.c

echo "2. stage B: the gcc build translates cbelle.c (and says its version: cBelle x.y.z)"
"$T/cbelle_a" --version | grep -q -x "cBelle [0-9]*\.[0-9]*\.[0-9]*"
"$T/cbelle_a" cbelle.c "$T/b.exe" --map "$T/b.map"

echo "3. stage C and D: the program translates itself, twice (in the emulator)"
"$T/x86emu" "$T/b.exe" cbelle.c "$T/c.exe" --map "$T/c.map"
"$T/x86emu" "$T/c.exe" cbelle.c "$T/d.exe"
cmp "$T/b.exe" "$T/c.exe"
cmp "$T/b.exe" "$T/d.exe"
cmp "$T/b.map" "$T/c.map"

echo "4. test.c: the same output and exit code with gcc and with cbelle"
gcc -funsigned-char -fwrapv -Dmain=cbelle_main -w -c tests/test.c -o "$T/test.o"
gcc -o "$T/test_gcc" "$T/test.o" "$T/boot.o"
set +e
"$T/test_gcc" > "$T/gcc.out"; G=$?
"$T/x86emu" "$T/c.exe" tests/test.c "$T/test.exe" || exit 1
"$T/x86emu" "$T/test.exe" > "$T/cbelle.out"; C=$?
set -e
cmp "$T/gcc.out" "$T/cbelle.out"
[ "$G" = "$C" ] || { echo "exit codes differ: gcc $G, cbelle $C"; exit 1; }
TEST_RC=$G

echo "5. the delivered cbelle.exe is the one of this source, and so are the delivered ones for Linux x64 and macOS"
if [ -f bin/cbelle.exe ]; then cmp bin/cbelle.exe "$T/b.exe"; else cp "$T/b.exe" bin/cbelle.exe; cp "$T/b.map" bin/cbelle.map; fi
"$T/cbelle_a" cbelle.c "$T/l6" --target linux-x64 --map "$T/l6.map"
if [ -f bin/cbelle-linux-x64 ]; then
    cmp bin/cbelle-linux-x64 "$T/l6"
    cmp bin/cbelle-linux-x64.map "$T/l6.map"
else
    cp "$T/l6" bin/cbelle-linux-x64
    cp "$T/l6.map" bin/cbelle-linux-x64.map
fi
# and the delivered ones for macOS (Mach-O; the one for Apple Silicon unsigned)
for TG in macos-x64 macos-arm64; do
    "$T/cbelle_a" cbelle.c "$T/cbelle_$TG" --target $TG
    if [ -f bin/cbelle-$TG ]; then cmp bin/cbelle-$TG "$T/cbelle_$TG"; else cp "$T/cbelle_$TG" bin/cbelle-$TG; fi
done
# on Linux x64 the delivered one runs: it translates itself into itself and cbelle.c for Windows into cbelle.exe
if [ "$(uname -s)/$(uname -m)" = "Linux/x86_64" ]; then
    cp bin/cbelle-linux-x64 "$T/cbelle_delivered"
    chmod +x "$T/cbelle_delivered"
    "$T/cbelle_delivered" cbelle.c "$T/l6b" --target linux-x64
    cmp bin/cbelle-linux-x64 "$T/l6b"
    "$T/cbelle_delivered" cbelle.c "$T/w.exe"
    cmp bin/cbelle.exe "$T/w.exe"
    # what VS Code starts: bin/cbelle (picks bin/cbelle-linux-x64) and .vscode/run.sh (longlong_test.c into out/, run
    # there)
    sh bin/cbelle --version | grep -q "^cBelle [0-9]"
    set +e
    sh .vscode/run.sh tests/longlong_test.c > "$T/run.txt"; R=$?
    set -e
    rm -f out/longlong_test
    rmdir out 2> /dev/null || true
    [ "$R" = "42" ] || { echo ".vscode/run.sh: exit code $R, 42 wanted"; exit 1; }
    tr -d '\r' < tests/longlong_test.out | cmp - "$T/run.txt"
fi

if command -v python3 > /dev/null; then
    echo "6. test.c for windows-arm64 in the A64 emulator (a64_emu.py): the output and exit code of gcc"
    "$T/cbelle_a" tests/test.c "$T/test_arm64.exe" --target windows-arm64
    set +e
    python3 tools/a64_emu.py "$T/test_arm64.exe" > "$T/arm64.out"; A=$?
    set -e
    cmp "$T/gcc.out" "$T/arm64.out"
    [ "$G" = "$A" ] || { echo "exit codes differ: gcc $G, ARM64 $A"; exit 1; }
fi

echo "7. test.c and cbelle.c for windows-x64: the gcc build and cbelle in the emulator write the same bytes (an x64"
echo "   Windows runs them: check.cmd)"
"$T/cbelle_a" tests/test.c "$T/test_x64a.exe" --target windows-x64
"$T/x86emu" "$T/c.exe" tests/test.c "$T/test_x64c.exe" --target windows-x64
cmp "$T/test_x64a.exe" "$T/test_x64c.exe"
"$T/cbelle_a" cbelle.c "$T/cbelle_x64a.exe" --target windows-x64
"$T/x86emu" "$T/c.exe" cbelle.c "$T/cbelle_x64c.exe" --target windows-x64
cmp "$T/cbelle_x64a.exe" "$T/cbelle_x64c.exe"

echo "7b. macos-x64: the gcc build and cbelle in the emulator write the same Mach-O programs (cbelle.c, console_test.c;"
echo "    tests/check_macos.sh runs them on a Mac)"
"$T/cbelle_a" cbelle.c "$T/cbelle_m6a" --target macos-x64
"$T/x86emu" "$T/c.exe" cbelle.c "$T/cbelle_m6c" --target macos-x64
cmp "$T/cbelle_m6a" "$T/cbelle_m6c"
"$T/cbelle_a" tests/console_test.c "$T/console_test_m6a" --target macos-x64 -I lib/macos/ -I lib/
"$T/x86emu" "$T/c.exe" tests/console_test.c "$T/console_test_m6c" --target macos-x64 -I lib/macos/ -I lib/
cmp "$T/console_test_m6a" "$T/console_test_m6c"
echo "    and macos-arm64 (Apple Silicon): the same"
"$T/cbelle_a" cbelle.c "$T/cbelle_m8a" --target macos-arm64
"$T/x86emu" "$T/c.exe" cbelle.c "$T/cbelle_m8c" --target macos-arm64
cmp "$T/cbelle_m8a" "$T/cbelle_m8c"
"$T/cbelle_a" tests/console_test.c "$T/console_test_m8a" --target macos-arm64 -I lib/macos/ -I lib/
"$T/x86emu" "$T/c.exe" tests/console_test.c "$T/console_test_m8c" --target macos-arm64 -I lib/macos/ -I lib/
cmp "$T/console_test_m8a" "$T/console_test_m8c"

# The programs of Linux for target $1 into $T/<name>_$2 (from the gcc build); with $3 they run, through $4 (an
# emulator, or nothing): board_test, struct_test, stage_a_test, locals_test, assign_test, values_test, static_test,
# if_test, goto_test, misc_test, va_test, printf_test, headers_test, pointers_test, short_test, fields_test, small_test,
# matrix_test, funcptr_test, struct_value_test, void_test macro_test struct_init_test nested_test small_c_test, schar_test, typedef_array_test, struct_place_test, bits_test, offsetof_test, gaps_test, scope_test, setjmp_test, pp_test, console_test, file_test, libc_test give their .out, the tests of the libraries the text of their line "// output:",
# the examples hello,
# args, runs their "// expect-output:" lines.
linux_check() {
    L="-I lib/linux/ -I lib/"  # with the / at the end: else cbelle puts a \ between a folder and a name
    P="board_test struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test"
    for p in $P console_test file_test libc_test; do
        "$T/cbelle_a" tests/$p.c "$T/${p}_$2" --target $1 $L
    done
    for p in tests/lib/*_test.c; do b=$(basename $p .c); "$T/cbelle_a" $p "$T/${b}_$2" --target $1 $L; done
    for p in hello args runs; do "$T/cbelle_a" $EX/common/$p.c "$T/ex_${p}_$2" --target $1 $L; done
    "$T/cbelle_a" tests/malloc_test.c "$T/malloc_test_$2" --target $1 $L
    "$T/cbelle_a" tests/argv_test.c "$T/argv_test_$2" --target $1 $L
    [ "$3" = "run" ] || return 0
    chmod +x "$T"/*_$2
    for p in $P; do
        $4 "$T/${p}_$2" | tr -d '\r' > "$T/$p.$2"
        tr -d '\r' < tests/$p.out | cmp - "$T/$p.$2"
    done
    mkdir "$T/ct_$2"
    set +e
    (cd "$T/ct_$2" && $4 ../console_test_$2 one two > ../console_test.$2); R=$?
    set -e
    [ "$R" = "3" ] || { echo "console_test for $1: exit code $R, 3 wanted"; exit 1; }
    tr -d '\r' < tests/console_test.out | cmp - "$T/console_test.$2"
    # FILE of <stdio.h>: it writes files, in a folder of its own; what it writes to stderr is not in file_test.out
    mkdir "$T/ft_$2"
    (cd "$T/ft_$2" && $4 ../file_test_$2 2> /dev/null > ../file_test.$2)
    tr -d '\r' < tests/file_test.out | cmp - "$T/file_test.$2"
    # the functions of the library tcc needs: it writes a file, in a folder of its own
    mkdir "$T/lt_$2"
    (cd "$T/lt_$2" && $4 ../libc_test_$2 > ../libc_test.$2)
    tr -d '\r' < tests/libc_test.out | cmp - "$T/libc_test.$2"
    # int main(int argc, char **argv) with three arguments: argv_test.out, exit code 3
    set +e
    $4 "$T/argv_test_$2" one two three > "$T/argv_test.$2"; R=$?
    set -e
    [ "$R" = "3" ] || { echo "argv_test for $1: exit code $R, 3 wanted"; exit 1; }
    tr -d '\r' < tests/argv_test.out | cmp - "$T/argv_test.$2"
    for p in tests/lib/*_test.c; do
        b=$(basename $p .c)
        want=$(grep '^// output: ' $p | cut -c12- | tr -d '\r')
        got=$($4 "$T/${b}_$2" < /dev/null | tail -1 | tr -d '\r')
        [ "$got" = "$want" ] || { echo "$b for $1: '$got', wanted '$want'"; exit 1; }
    done
    want=$(grep '^// output: ' tests/malloc_test.c | cut -c12- | tr -d '\r')
    got=$($4 "$T/malloc_test_$2" < /dev/null | tail -1 | tr -d '\r')
    [ "$got" = "$want" ] || { echo "malloc_test for $1: '$got', wanted '$want'"; exit 1; }
    for p in hello args runs; do
        want=$(grep '^// expect-output: ' $EX/common/$p.c | cut -c19- | tr -d '\r')
        rm -f "$T/runs.txt"  # runs counts its starts in it
        got=$(cd "$T" && $4 ./ex_${p}_$2 < /dev/null | tr -d '\r')
        [ "$got" = "$want" ] || { echo "example $p for $1: not its expect-output lines"; exit 1; }
    done
}

echo "8. linux-x86 and linux-x64: board_test.c, struct_test.c, stage_a_test.c, locals_test.c,"
echo "   console_test.c, the tests of the libraries, malloc_test.c and the examples hello, args, runs of $EX/common as"
echo "   ELF programs, linked against the 32-bit libc (/lib/ld-linux.so.2)"
if [ -e /lib/ld-linux.so.2 ] && [ "$(uname -m)" = "x86_64" -o "$(uname -m)" = "i686" ]; then
    linux_check linux-x86 lx run
else
    linux_check linux-x86 lx
    echo "   (no 32-bit libc for x86 here: translated only)"
fi
echo "   linux-x64: the same programs as ELF of 64 bits (/lib64/ld-linux-x86-64.so.2)"
if [ -e /lib64/ld-linux-x86-64.so.2 ] && [ "$(uname -m)" = "x86_64" ]; then
    linux_check linux-x64 l6 run
else
    linux_check linux-x64 l6
    echo "   (no Linux on x64 here: translated only)"
fi

echo "8b. longlong_test.c (long long) for linux-x64: the output and exit code of gcc"
gcc -funsigned-char -fwrapv -w -o "$T/longlong_gcc" tests/longlong_test.c
set +e
"$T/longlong_gcc" > "$T/longlong.gcc"; G=$?
set -e
tr -d '\r' < tests/longlong_test.out | cmp - "$T/longlong.gcc"
[ "$G" = "42" ] || { echo "longlong_test with gcc: exit code $G, 42 wanted"; exit 1; }
"$T/cbelle_a" tests/longlong_test.c "$T/longlong_l6" --target linux-x64
chmod +x "$T/longlong_l6"
if [ -e /lib64/ld-linux-x86-64.so.2 ] && [ "$(uname -m)" = "x86_64" ]; then
    set +e
    "$T/longlong_l6" > "$T/longlong.l6"; C=$?
    set -e
    cmp "$T/longlong.gcc" "$T/longlong.l6"
    [ "$C" = "42" ] || { echo "longlong_test for linux-x64: exit code $C, 42 wanted"; exit 1; }
else
    echo "   (no Linux on x64 here: translated only)"
fi
echo "   longlong_calls_test.c (long long in calls, printf of lib/printf.c) for linux-x64 and linux-x86: its .out, that"
echo "   of gcc; longlong_test.c for linux-x86: the output of gcc -m32 (a long long in a struct on a multiple of 4)"
gcc -funsigned-char -fwrapv -w -o "$T/llcalls_gcc" tests/longlong_calls_test.c
set +e
"$T/llcalls_gcc" > "$T/llcalls.gcc"; G=$?
set -e
tr -d '\r' < tests/longlong_calls_test.out | cmp - "$T/llcalls.gcc"
[ "$G" = "42" ] || { echo "longlong_calls_test with gcc: exit code $G, 42 wanted"; exit 1; }
echo "   mix64_test.c (int, unsigned and long long mixed as in C) for linux-x64 and linux-x86: its .out, that of gcc"
gcc -funsigned-char -fwrapv -w -o "$T/mix64_gcc" tests/mix64_test.c
set +e
"$T/mix64_gcc" > "$T/mix64.gcc"; G=$?
set -e
tr -d '\r' < tests/mix64_test.out | cmp - "$T/mix64.gcc"
[ "$G" = "42" ] || { echo "mix64_test with gcc: exit code $G, 42 wanted"; exit 1; }
echo "   long_test.c (long as in C: 64 bits on linux-x64, 32 on linux-x86) for both: its .out, that of gcc"
gcc -funsigned-char -fwrapv -w -o "$T/long_gcc" tests/long_test.c
set +e
"$T/long_gcc" > "$T/long.gcc"; G=$?
set -e
tr -d '\r' < tests/long_test.out | cmp - "$T/long.gcc"
[ "$G" = "42" ] || { echo "long_test with gcc: exit code $G, 42 wanted"; exit 1; }
for t in linux-x64:l6 linux-x86:lx; do
    "$T/cbelle_a" tests/long_test.c "$T/long_${t#*:}" --target ${t%:*} -I lib/linux/ -I lib/
    chmod +x "$T/long_${t#*:}"
    "$T/cbelle_a" tests/mix64_test.c "$T/mix64_${t#*:}" --target ${t%:*} -I lib/linux/ -I lib/ > /dev/null
    chmod +x "$T/mix64_${t#*:}"
    "$T/cbelle_a" tests/longlong_calls_test.c "$T/llcalls_${t#*:}" --target ${t%:*} -I lib/linux/ -I lib/
    "$T/cbelle_a" tests/longlong_test.c "$T/longlong_${t#*:}" --target ${t%:*}
    chmod +x "$T/llcalls_${t#*:}" "$T/longlong_${t#*:}"
done
if [ -e /lib64/ld-linux-x86-64.so.2 ] && [ "$(uname -m)" = "x86_64" ]; then
    set +e
    "$T/llcalls_l6" > "$T/llcalls.l6"; C=$?
    set -e
    cmp "$T/llcalls.gcc" "$T/llcalls.l6"
    [ "$C" = "42" ] || { echo "longlong_calls_test for linux-x64: exit code $C, 42 wanted"; exit 1; }
    set +e
    "$T/mix64_l6" > "$T/mix64.l6"; C=$?
    set -e
    cmp "$T/mix64.gcc" "$T/mix64.l6"
    [ "$C" = "42" ] || { echo "mix64_test for linux-x64: exit code $C, 42 wanted"; exit 1; }
    set +e
    "$T/long_l6" > "$T/long.l6"; C=$?
    set -e
    cmp "$T/long.gcc" "$T/long.l6"
    [ "$C" = "42" ] || { echo "long_test for linux-x64: exit code $C, 42 wanted"; exit 1; }
fi
if [ -e /lib/ld-linux.so.2 ] && [ "$(uname -m)" = "x86_64" -o "$(uname -m)" = "i686" ]; then
    set +e
    "$T/llcalls_lx" > "$T/llcalls.lx"; C=$?
    set -e
    cmp "$T/llcalls.gcc" "$T/llcalls.lx"
    [ "$C" = "42" ] || { echo "longlong_calls_test for linux-x86: exit code $C, 42 wanted"; exit 1; }
    set +e
    "$T/mix64_lx" > "$T/mix64.lx"; C=$?
    set -e
    cmp "$T/mix64.gcc" "$T/mix64.lx"
    [ "$C" = "42" ] || { echo "mix64_test for linux-x86: exit code $C, 42 wanted"; exit 1; }
    set +e
    "$T/long_lx" > "$T/long.lx"; C=$?
    set -e
    cmp "$T/long.gcc" "$T/long.lx"
    [ "$C" = "42" ] || { echo "long_test for linux-x86: exit code $C, 42 wanted"; exit 1; }
    if gcc -m32 -funsigned-char -fwrapv -w -o "$T/longlong_gcc32" tests/longlong_test.c 2> /dev/null; then
        set +e
        "$T/longlong_gcc32" > "$T/longlong.gcc32"; G=$?
        "$T/longlong_lx" > "$T/longlong.lx"; C=$?
        set -e
        cmp "$T/longlong.gcc32" "$T/longlong.lx"
        [ "$C" = "$G" ] || { echo "longlong_test for linux-x86: exit code $C, $G wanted (gcc -m32)"; exit 1; }
    else
        echo "   (no gcc -m32 here: longlong_test.c for linux-x86 translated only)"
    fi
else
    echo "   (no 32-bit libc for x86 here: translated only)"
fi

echo "9. linux-arm: the same programs for ARM (armhf), on an ARM Linux or in qemu-arm with the libc of"
echo "   gcc-arm-linux-gnueabihf (/usr/arm-linux-gnueabihf)"
if [ -e /lib/ld-linux-armhf.so.3 ] && [ "$(uname -m)" = "armv7l" -o "$(uname -m)" = "armv6l" ]; then
    linux_check linux-arm la run
elif command -v qemu-arm > /dev/null && [ -e /usr/arm-linux-gnueabihf/lib/ld-linux-armhf.so.3 ]; then
    export QEMU_LD_PREFIX=/usr/arm-linux-gnueabihf
    linux_check linux-arm la run qemu-arm
else
    linux_check linux-arm la
    echo "   (no ARM Linux and no qemu-arm with the armhf libc here: translated only)"
fi
echo "   linux-arm64: the same programs as ELF of 64 bits for ARM64, on an ARM64 Linux or in qemu-aarch64 with the"
echo "   libc of gcc-aarch64-linux-gnu (/usr/aarch64-linux-gnu)"
A64_RUN=""
if [ -e /lib/ld-linux-aarch64.so.1 ] && [ "$(uname -m)" = "aarch64" ]; then
    A64_RUN="run"
    linux_check linux-arm64 l8 run
elif command -v qemu-aarch64 > /dev/null && [ -e /usr/aarch64-linux-gnu/lib/ld-linux-aarch64.so.1 ]; then
    A64_RUN="env QEMU_LD_PREFIX=/usr/aarch64-linux-gnu qemu-aarch64"
    linux_check linux-arm64 l8 run "$A64_RUN"
else
    linux_check linux-arm64 l8
    echo "   (no ARM64 Linux and no qemu-aarch64 with its libc here: translated only)"
fi
echo "   linux-arm64: longlong_test.c (long long), the output of gcc"
"$T/cbelle_a" tests/longlong_test.c "$T/longlong_l8" --target linux-arm64
chmod +x "$T/longlong_l8"
if [ -n "$A64_RUN" ]; then
    R=""
    [ "$A64_RUN" = "run" ] || R="$A64_RUN"
    set +e
    $R "$T/longlong_l8" > "$T/longlong.l8"; C=$?
    set -e
    cmp "$T/longlong.gcc" "$T/longlong.l8"
    [ "$C" = "42" ] || { echo "longlong_test for linux-arm64: exit code $C, 42 wanted"; exit 1; }
else
    echo "   (translated only)"
fi
echo "   linux-arm64: longlong_calls_test.c, mix64_test.c and long_test.c, the output of gcc"
"$T/cbelle_a" tests/mix64_test.c "$T/mix64_l8" --target linux-arm64 -I lib/linux/ -I lib/ > /dev/null
"$T/cbelle_a" tests/long_test.c "$T/long_l8" --target linux-arm64 -I lib/linux/ -I lib/
chmod +x "$T/mix64_l8" "$T/long_l8"
if [ -n "$A64_RUN" ]; then
    R=""
    [ "$A64_RUN" = "run" ] || R="$A64_RUN"
    set +e
    $R "$T/mix64_l8" > "$T/mix64.l8"; C=$?
    set -e
    cmp "$T/mix64.gcc" "$T/mix64.l8"
    [ "$C" = "42" ] || { echo "mix64_test for linux-arm64: exit code $C, 42 wanted"; exit 1; }
    set +e
    $R "$T/long_l8" > "$T/long.l8"; C=$?
    set -e
    cmp "$T/long.gcc" "$T/long.l8"
    [ "$C" = "42" ] || { echo "long_test for linux-arm64: exit code $C, 42 wanted"; exit 1; }
fi
"$T/cbelle_a" tests/longlong_calls_test.c "$T/llcalls_l8" --target linux-arm64 -I lib/linux/ -I lib/
chmod +x "$T/llcalls_l8"
if [ -n "$A64_RUN" ]; then
    R=""
    [ "$A64_RUN" = "run" ] || R="$A64_RUN"
    set +e
    $R "$T/llcalls_l8" > "$T/llcalls.l8"; C=$?
    set -e
    cmp "$T/llcalls.gcc" "$T/llcalls.l8"
    [ "$C" = "42" ] || { echo "longlong_calls_test for linux-arm64: exit code $C, 42 wanted"; exit 1; }
else
    echo "   (translated only)"
fi
echo "   float and double: double_test.c, float_test.c, fp_calls_test.c, fp_layout_test.c, fp_libc_test.c (printf,"
echo "   strtod, sqrt ... of glibc and libm), printf_float_test.c (lib/printf.c, lib/strtod.c), math_test.c for linux-x64,"
echo "   linux-x86 and linux-arm64: the output of gcc (.out)"
# fp_check <target> <tag> <runner, or "-" when it cannot run here>
fp_check() {
    for p in double_test float_test fp_calls_test fp_layout_test fp_libc_test printf_float_test math_test; do
        "$T/cbelle_a" tests/$p.c "$T/${p}_$2" --target $1 -I lib/linux/ -I lib/ > /dev/null
        chmod +x "$T/${p}_$2"
        [ "$3" = "-" ] && continue
        o=tests/$p.out
        [ $p = fp_layout_test ] && [ $1 = linux-x86 ] && o=tests/fp_layout_test.linux-x86.out
        set +e
        $3 "$T/${p}_$2" > "$T/$p.$2"; C=$?
        set -e
        tr -d '\r' < $o | cmp - "$T/$p.$2"
        [ "$C" = "42" ] || { echo "$p for $1: exit code $C, 42 wanted"; exit 1; }
    done
    [ "$3" = "-" ] && echo "   ($1: translated only)"
    return 0
}
if [ -e /lib64/ld-linux-x86-64.so.2 ] && [ "$(uname -m)" = "x86_64" ]; then fp_check linux-x64 l6 env; else fp_check linux-x64 l6 -; fi
if [ -e /lib/ld-linux.so.2 ] && [ "$(uname -m)" = "x86_64" -o "$(uname -m)" = "i686" ]; then
    fp_check linux-x86 lx env
    # signal_test.c: a handler of the program, called by the libc (only on linux-x86 so far: on the targets of System
    # V x64 and ARM the libc passes the signal in a register, where cBelle's functions do not take it)
    "$T/cbelle_a" tests/signal_test.c "$T/signal_lx" --target linux-x86 -I lib/linux/ -I lib/ > /dev/null
    chmod +x "$T/signal_lx"
    set +e
    "$T/signal_lx" > "$T/signal.lx"; C=$?
    set -e
    tr -d '\r' < tests/signal_test.out | cmp - "$T/signal.lx"
    [ "$C" = "42" ] || { echo "signal_test for linux-x86: exit code $C, 42 wanted"; exit 1; }
else fp_check linux-x86 lx -; fi
if [ -n "$A64_RUN" ] && [ "$A64_RUN" != "run" ]; then fp_check linux-arm64 l8 "$A64_RUN"
elif [ -n "$A64_RUN" ]; then fp_check linux-arm64 l8 env
else fp_check linux-arm64 l8 -; fi

# cbelle for Linux on target $1 (into $T/cbelle_$2, through $3: an emulator, or nothing) translates itself into
# itself, cbelle.c for Windows into the cbelle.exe and cbelle.map of stage B, and console_test.c with -I folders
# without a / at the end (a / between them and the name) as the gcc build does
self_check() {
    "$T/cbelle_a" cbelle.c "$T/cbelle_$2" --target $1
    chmod +x "$T/cbelle_$2"
    $3 "$T/cbelle_$2" cbelle.c "$T/cbelle_${2}_2" --target $1
    cmp "$T/cbelle_$2" "$T/cbelle_${2}_2"
    $3 "$T/cbelle_$2" cbelle.c "$T/cbelle_$2.exe" --map "$T/cbelle_$2.map"
    cmp "$T/b.exe" "$T/cbelle_$2.exe"
    cmp "$T/b.map" "$T/cbelle_$2.map"
    $3 "$T/cbelle_$2" tests/console_test.c "$T/console_test_${2}_2" --target $1 -I lib/linux -I lib
    cmp "$T/console_test_$2" "$T/console_test_${2}_2"
}

echo "10. cbelle for Linux (cbelle.c for linux-x86, linux-x64, linux-arm and linux-arm64, with the libc part of the"
echo "    system) translates itself into itself and cbelle.c for Windows into the cbelle.exe of stage B"
if [ -e /lib/ld-linux.so.2 ] && [ "$(uname -m)" = "x86_64" -o "$(uname -m)" = "i686" ]; then
    self_check linux-x86 lx
else
    echo "   (no 32-bit libc for x86 here: linux-x86 not run)"
fi
if [ -e /lib64/ld-linux-x86-64.so.2 ] && [ "$(uname -m)" = "x86_64" ]; then
    self_check linux-x64 l6
else
    echo "   (no Linux on x64 here: linux-x64 not run)"
fi
if [ -e /lib/ld-linux-armhf.so.3 ] && [ "$(uname -m)" = "armv7l" -o "$(uname -m)" = "armv6l" ]; then
    self_check linux-arm la
elif command -v qemu-arm > /dev/null && [ -e /usr/arm-linux-gnueabihf/lib/ld-linux-armhf.so.3 ]; then
    self_check linux-arm la qemu-arm
else
    echo "   (no ARM Linux and no qemu-arm with the armhf libc here: linux-arm not run)"
fi
if [ "$A64_RUN" = "run" ]; then
    self_check linux-arm64 l8
elif [ -n "$A64_RUN" ]; then
    self_check linux-arm64 l8 "$A64_RUN"
else
    echo "   (no ARM64 Linux and no qemu-aarch64 with its libc here: linux-arm64 not run)"
fi

echo "10b. linux-arm64 with --based: a pointer is an offset of 32 bits to x28, the start of the program (as macOS on"
echo "     Apple Silicon needs it): the programs of step 8, longlong_test.c, and cbelle translates itself"
if [ "$A64_RUN" = "run" ]; then
    linux_check "linux-arm64 --based" b8 run
    self_check "linux-arm64 --based" b8
elif [ -n "$A64_RUN" ]; then
    linux_check "linux-arm64 --based" b8 run "$A64_RUN"
    self_check "linux-arm64 --based" b8 "$A64_RUN"
else
    linux_check "linux-arm64 --based" b8
    echo "   (no ARM64 Linux and no qemu-aarch64 with its libc here: translated only)"
fi
if [ -n "$A64_RUN" ]; then
    R=""
    [ "$A64_RUN" = "run" ] || R="$A64_RUN"
    "$T/cbelle_a" tests/longlong_test.c "$T/longlong_b8" --target linux-arm64 --based
    chmod +x "$T/longlong_b8"
    set +e
    $R "$T/longlong_b8" > "$T/longlong.b8"; C=$?
    set -e
    cmp "$T/longlong.gcc" "$T/longlong.b8"
    [ "$C" = "42" ] || { echo "longlong_test for linux-arm64 --based: exit code $C, 42 wanted"; exit 1; }
fi

echo "11. the bootstrap with the other C compilers here (bootstrap.sh): tcc, clang, and as C++ g++, clang++"
for cc in tcc clang g++ clang++; do
    if command -v $cc > /dev/null; then
        sh bootstrap/bootstrap.sh $cc > "$T/bootstrap_$cc.txt" || { cat "$T/bootstrap_$cc.txt"; exit 1; }
        rm -f bootstrap/cbelle_new
        echo "   $cc: the same bytes"
    else
        echo "   ($cc is not here)"
    fi
done

# Every program of cbelle is C++ with the same meaning too (C++17, without -fpermissive: a string goes into a
# const char *, main is int main, the functions of a DLL and of the libc keep their names of C with extern "C").
echo "12. C++ (g++): cbelle.c and boot.c without a warning, and that cbelle writes the bytes of stage B; test.c and"
echo "    longlong_test.c the output of gcc; the examples the output of gcc (with the console of examples/gcc); the"
echo "    tests, the library and the examples translate for each target"
if command -v g++ > /dev/null; then
    X="-x c++ -std=c++17 -funsigned-char -fwrapv"
    g++ $X -pedantic -Wall -Wextra -Werror -Dmain=cbelle_main -c cbelle.c -o "$T/cbelle_x.o"
    g++ $X -pedantic -Wall -Wextra -Werror -c bootstrap/boot.c -o "$T/boot_x.o"
    g++ -o "$T/cbelle_x" "$T/cbelle_x.o" "$T/boot_x.o"
    "$T/cbelle_x" cbelle.c "$T/x.exe" --map "$T/x.map"
    cmp "$T/b.exe" "$T/x.exe"
    cmp "$T/b.map" "$T/x.map"
    # the warnings these tests provoke on purpose (an overflow, %lld with a long of 64 bits) are no errors of C++
    E="-pedantic-errors -Werror=write-strings -Wno-overflow -Wno-format"
    g++ $X $E -Dmain=cbelle_main -c tests/test.c -o "$T/test_x.o"
    g++ -o "$T/test_x" "$T/test_x.o" "$T/boot_x.o"
    set +e
    "$T/test_x" > "$T/gxx.out"; GX=$?
    set -e
    cmp "$T/gcc.out" "$T/gxx.out"
    [ "$GX" = "$TEST_RC" ] || { echo "test.c: exit code $GX with g++, $TEST_RC with gcc"; exit 1; }
    g++ $X $E -o "$T/longlong_x" tests/longlong_test.c
    set +e
    "$T/longlong_x" > "$T/longlong.gxx"; GX=$?
    set -e
    cmp "$T/longlong.gcc" "$T/longlong.gxx"
    [ "$GX" = "42" ] || { echo "longlong_test with g++: exit code $GX, 42 wanted"; exit 1; }
    # each example is built; the ones without a clock (millis: bench measures, blink runs on) run and are compared
    for p in examples/common/*.c; do
        b=$(basename $p .c)
        gcc -funsigned-char -fwrapv -w -I examples/gcc -o "$T/ex_gcc_$b" $p
        g++ $X $E -I examples/gcc -o "$T/ex_gxx_$b" $p
        grep -q "millis()" $p && continue
        rm -f "$T/runs.txt"
        (cd "$T" && ./ex_gcc_$b < /dev/null > ex_gcc_$b.out)
        rm -f "$T/runs.txt"
        (cd "$T" && ./ex_gxx_$b < /dev/null > ex_gxx_$b.out)
        cmp "$T/ex_gcc_$b.out" "$T/ex_gxx_$b.out"
    done
    # the defines of cbelle for a target (gcc's own of this system off)
    B="-D__CBELLE__ -U__x86_64__ -U__linux__ -U__unix__ -Ulinux -Uunix"
    for t in windows:"-D_WIN32 -D__i386__ $B" linux:"-D__CBELLE__" macos:"-D__CBELLE__ -D__APPLE__ -U__linux__" \
             pico:"-D__arm__ $B" pico2:"-D__arm__ $B" \
             esp32:"-D__xtensa__ $B" esp32s3:"-D__xtensa__ $B" esp32c3:"-D__riscv $B" esp32s31:"-D__riscv $B" \
             wasi:"-D__wasm__ $B"; do
        n=${t%%:*}
        D="${t#*:} -I lib/$n -I lib"
        for p in tests/board_test.c tests/struct_test.c examples/common/*.c; do g++ $X $E -fsyntax-only $D $p; done
    done
    W="-D_WIN32 -D__i386__ $B -I lib/windows -I lib"
    for p in tests/unsigned.c tests/imports.c tests/console_test.c tests/lib/*_test.c examples/windows/msgbox.c; do
        g++ $X $E -fsyntax-only $W $p
    done
    # window.c: (unsigned)WndProc, the address of a function as an unsigned, is C++ with 32 bits (as on Windows x86);
    # __stdcall is the attribute of gcc there
    # (in the repository of Asmonite it is ../examples/windows_intel/window.c)
    WC=examples/windows/window.c
    [ -f $WC ] || WC=../examples/windows_intel/window.c
    if g++ -m32 -x c++ -fsyntax-only /dev/null 2> /dev/null; then
        g++ -m32 $X $E -fsyntax-only $W "-D__stdcall=__attribute__((stdcall))" $WC
    fi
    g++ $X $E -fsyntax-only $W -I tests/inc/lib tests/includes.c
    for p in tests/console_test.c tests/lib/*_test.c examples/linux/*.c; do
        g++ $X $E -fsyntax-only -D__CBELLE__ -I lib/linux -I lib $p
    done
else
    echo "   (no g++ here)"
fi

echo "13. cbrun (the uploader, cbrun/cbrun.c): translated for Windows, Linux, macOS and wasm; on Linux x64 with python3"
echo "    its tests without a board: a console (fake_console.py: blink into the RAM and into the flash), the boot ROM"
echo "    of the ESP boards and the Picos with their drive (fake_rom.py, fake_pico.py: cbrun prepare); cbrun.wasm in"
echo "    node (cbrun/wasm_host.mjs) with the console and the boot ROM"
"$T/cbelle_a" cbrun/cbrun.c "$T/cbrun.exe" -I lib/windows/ -I lib/
for t in linux-x86 linux-x64 linux-arm linux-arm64; do
    "$T/cbelle_a" cbrun/cbrun.c "$T/cbrun_$t" --target $t -I lib/linux/ -I lib/
done
for t in macos-x64 macos-arm64; do "$T/cbelle_a" cbrun/cbrun.c "$T/cbrun_$t" --target $t -I lib/macos/ -I lib/; done
L6="$(uname -s)/$(uname -m)"
if command -v python3 > /dev/null && [ -e /lib64/ld-linux-x86-64.so.2 ] && [ "$L6" = "Linux/x86_64" ]; then
    C="$T/cbrun_linux-x64"
    chmod +x "$C"
    for b in esp32 pico2; do
        "$T/cbelle_a" $EX/common/blink.c "$T/blink_$b" --map "$T/blink_$b.map" --target $b -I lib/$b/ -I lib/
    done
    python3 cbrun/fake_console.py "$C" "$T/blink_esp32"
    python3 cbrun/fake_console.py "$C" "$T/blink_pico2" --boot
    # --board: the console names its board (packet H); another one ends cbrun, no H (ESP32, S3) is no check
    python3 cbrun/fake_console.py "$C" "$T/blink_pico2" --board pico2 "Raspberry Pi Pico 2 W"
    python3 cbrun/fake_console.py "$C" "$T/blink_pico2" --board pico "Raspberry Pi Pico 2"
    python3 cbrun/fake_console.py "$C" "$T/blink_esp32" --boot --board esp32 ""
    while read -r board rest; do
        python3 cbrun/fake_rom.py "$C" $board cbrun/consoles $rest
    done << 'EOF'
esp32 --console none --fs none
esp32s3 --console old --refuse 5
esp32c3 --console same --fs help
esp32s31 --console same --force
esp32 --console same --fs none
esp32c3 --chip 9
EOF
    while read -r board rest; do
        python3 cbrun/fake_pico.py "$C" $board cbrun/consoles $rest
    done << 'EOF'
pico --console none --fs none
pico2 --console old --w
pico --console same --fs help
pico2 --console same --fs help --w --force
pico --console old
pico2 --console none --no-port
EOF
    # cbrun.wasm, the cbrun of the page (web/), in node with the port of the fakes (cbrun/wasm_host.mjs): the same
    # tests of the console and of the boot ROM (the Picos need the drive and 1200 baud of the page: not here)
    if command -v node > /dev/null && node -e "process.exit(typeof WebAssembly.Suspending === 'function' ? 0 : 1)"; then
        "$T/cbelle_a" cbrun/cbrun.c "$T/cbrun.wasm" --target wasm32-wasi -I lib/wasi/ -I lib/
        W="$T/cbrun_wasm.sh"
        printf '#!/bin/sh\nexec node "%s/cbrun/wasm_host.mjs" "%s" "$@"\n' "$(pwd)" "$T/cbrun.wasm" > "$W"
        chmod +x "$W"
        python3 cbrun/fake_console.py "$W" "$T/blink_esp32"
        python3 cbrun/fake_console.py "$W" "$T/blink_pico2" --boot
        python3 cbrun/fake_console.py "$W" "$T/blink_pico2" --board pico "Raspberry Pi Pico 2"
        while read -r board rest; do
            python3 cbrun/fake_rom.py "$W" $board cbrun/consoles $rest
        done << 'EOF'
esp32 --console none --fs none
esp32s3 --console old --refuse 5
esp32c3 --console same --fs help
esp32c3 --chip 9
EOF
    else
        echo "   (no node with JSPI here: cbrun.wasm translated only)"
        "$T/cbelle_a" cbrun/cbrun.c "$T/cbrun.wasm" --target wasm32-wasi -I lib/wasi/ -I lib/
    fi
else
    echo "   (no Linux on x64 with python3 here: translated only)"
fi

echo "14. wasm32-wasi: bin/cbelle.wasm is the one of cbelle.c; test.c (the output of gcc), hello.c, args.c (with two"
echo "    arguments), board_test.c, struct_test.c, stage_a_test.c, locals_test.c, assign_test.c, values_test.c, static_test.c, if_test.c, goto_test.c, misc_test.c, va_test.c, printf_test.c, headers_test.c, pointers_test.c, short_test.c, fields_test.c, small_test.c, matrix_test.c, funcptr_test.c, struct_value_test.c, void_test.c, macro_test.c, struct_init_test.c, nested_test.c, small_c_test.c, schar_test.c, typedef_array_test.c, struct_place_test.c, bits_test.c, offsetof_test.c, gaps_test.c, scope_test.c, pp_test.c, console_test.c, malloc_test.c and"
echo "    heap_test.c in node"
echo "    (node:wasi, tests/wasm_run.mjs); cbelle.wasm in node translates cbelle.c into the cbelle.exe of stage B and"
echo "    into itself; the page of web/ (web/test_web.mjs: its examples and the same two fixed points)"
"$T/cbelle_a" cbelle.c "$T/cbelle.wasm" --target wasm32-wasi
cmp bin/cbelle.wasm "$T/cbelle.wasm" || { echo "bin/cbelle.wasm is not the one of cbelle.c"; exit 1; }
EXC=../examples/common
[ -f $EXC/hello.c ] || EXC=examples/common
"$T/cbelle_a" tests/test.c "$T/test.wasm" --target wasm32-wasi
for p in tests/board_test.c tests/struct_test.c tests/stage_a_test.c tests/locals_test.c tests/assign_test.c tests/values_test.c tests/static_test.c tests/if_test.c tests/goto_test.c tests/misc_test.c tests/va_test.c tests/printf_test.c tests/headers_test.c tests/pointers_test.c tests/short_test.c tests/fields_test.c tests/small_test.c tests/matrix_test.c tests/funcptr_test.c tests/struct_value_test.c tests/void_test.c tests/macro_test.c tests/struct_init_test.c tests/nested_test.c tests/small_c_test.c tests/schar_test.c tests/typedef_array_test.c tests/struct_place_test.c tests/bits_test.c tests/offsetof_test.c tests/gaps_test.c tests/scope_test.c tests/pp_test.c tests/console_test.c \
         tests/malloc_test.c tests/heap_test.c $EXC/hello.c $EXC/args.c; do
    # (with the / at the end, as in step 7b: else cbelle_a puts a \ between a folder and a name)
    "$T/cbelle_a" $p "$T/$(basename $p .c).wasm" --target wasm32-wasi -I lib/wasi/ -I lib/
done
# node 22 or later: node 20 aborts in its WASI when a program grows its memory (malloc_test)
NODE_OK="require('node:wasi'); process.exit(+process.versions.node.split('.')[0] < 22 ? 1 : 0)"
if command -v node > /dev/null && node -e "$NODE_OK" 2> /dev/null; then
    set +e
    node tests/wasm_run.mjs "$T/test.wasm" > "$T/test.wasm.out"; G=$?
    set -e
    [ "$G" = "$TEST_RC" ] || { echo "test.wasm: exit code $G, $TEST_RC wanted"; exit 1; }
    cmp "$T/gcc.out" "$T/test.wasm.out"
    for b in board_test struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test; do
        node tests/wasm_run.mjs "$T/$b.wasm" > "$T/$b.wasm.out"
        tr -d '\r' < tests/$b.out | cmp - "$T/$b.wasm.out"
    done
    R=$(pwd)/tests/wasm_run.mjs
    set +e
    (cd "$T" && node "$R" console_test.wasm one two > console_test.wasm.out); G=$?
    set -e
    [ "$G" = "3" ] || { echo "console_test.wasm: exit code $G, 3 wanted"; exit 1; }
    tr -d '\r' < tests/console_test.out | cmp - "$T/console_test.wasm.out"
    mkdir "$T/ft_wasm"
    "$T/cbelle_a" tests/file_test.c "$T/ft_wasm/file_test.wasm" --target wasm32-wasi -I lib/wasi/ -I lib/
    (cd "$T/ft_wasm" && node "$R" file_test.wasm 2> /dev/null > ../file_test.wasm.out)
    tr -d '\r' < tests/file_test.out | cmp - "$T/file_test.wasm.out"
    mkdir "$T/lt_wasm"
    "$T/cbelle_a" tests/libc_test.c "$T/lt_wasm/libc_test.wasm" --target wasm32-wasi -I lib/wasi/ -I lib/
    (cd "$T/lt_wasm" && node "$R" libc_test.wasm > ../libc_test.wasm.out)
    tr -d '\r' < tests/libc_test.out | cmp - "$T/libc_test.wasm.out"
    node tests/wasm_run.mjs "$T/malloc_test.wasm" | grep -qx "malloc: 6 of 6 ok"
    node tests/wasm_run.mjs "$T/heap_test.wasm" | grep -qx "heap: 1 GB ok"
    node tests/wasm_run.mjs "$T/hello.wasm" | grep -qx "Hello, world!"
    node tests/wasm_run.mjs "$T/args.wasm" one two | grep -qx "2 words"
    "$T/cbelle_a" tests/argv_test.c "$T/argv_test.wasm" --target wasm32-wasi -I lib/wasi/ -I lib/
    set +e
    node tests/wasm_run.mjs "$T/argv_test.wasm" one two three > "$T/argv_test.wasm.out"; G=$?
    set -e
    [ "$G" = "3" ] || { echo "argv_test.wasm: exit code $G, 3 wanted"; exit 1; }
    tr -d '\r' < tests/argv_test.out | cmp - "$T/argv_test.wasm.out"
    # long long (the pair $a and $hi, i64 for each operation), float and double (f32, f64) and <math.h> (math_wasm.c)
    # on wasm: the output of gcc, exit code 42
    for b in longlong_test longlong_calls_test mix64_test double_test float_test fp_calls_test fp_layout_test \
             printf_float_test math_test; do
        "$T/cbelle_a" tests/$b.c "$T/$b.wasm" --target wasm32-wasi -I lib/wasi/ -I lib/ 2> /dev/null
        set +e
        node tests/wasm_run.mjs "$T/$b.wasm" > "$T/$b.wasm.out"; G=$?
        set -e
        [ "$G" = "42" ] || { echo "$b.wasm: exit code $G, 42 wanted"; exit 1; }
        tr -d '\r' < tests/$b.out | cmp - "$T/$b.wasm.out"
    done
    # cbelle.wasm sees the folder it runs in: cbelle.c copied there
    cp cbelle.c "$T/cbelle.c"
    (cd "$T" && node "$R" cbelle.wasm cbelle.c c_wasm.exe --map c_wasm.map)
    cmp "$T/b.exe" "$T/c_wasm.exe"
    cmp "$T/b.map" "$T/c_wasm.map"
    (cd "$T" && node "$R" cbelle.wasm cbelle.c c_wasm.wasm --target wasm32-wasi)
    cmp "$T/cbelle.wasm" "$T/c_wasm.wasm"
    # the page of web/: its WASI (wasi.mjs) translates and runs its examples in node, and cbelle.c into the seeds
    if command -v python3 > /dev/null; then
        python3 web/build.py > /dev/null
        node web/test_web.mjs > "$T/web.txt" || { cat "$T/web.txt"; echo "web/test_web.mjs failed"; exit 1; }
    fi
else
    echo "   (no node 22 or later here: translated only)"
fi

echo "OK ($(wc -l < cbelle.c) lines, $(wc -c < "$T/b.exe") bytes)"
