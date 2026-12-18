#!/bin/sh
# The check of cbelle on a Mac (with the Command Line Tools: xcode-select --install), with Intel or with Apple Silicon.
# The bootstrap with clang (cbelle for macos-x64 on Intel, for macos-arm64 on Apple Silicon), the fixed point, and the
# programs with their expected output: for macos-x64 on Intel, for macos-arm64 on Apple Silicon (natively, each one
# signed with codesign -s -) and there also for macos-x64 if Rosetta 2 is installed (softwareupdate
# --install-rosetta).
# It ends with "OK" and exit code 0, or stops at the first step that fails.
set -e
cd "$(dirname "$0")/.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
# the targets whose programs run here
case "$(uname -s)/$(uname -m)" in
    Darwin/x86_64) TARGETS="macos-x64" ;;
    Darwin/arm64)
        TARGETS="macos-arm64"
        if arch -x86_64 /usr/bin/true 2> /dev/null; then
            TARGETS="macos-arm64 macos-x64"
            echo "(Apple Silicon: the programs for macos-arm64 run natively, those for macos-x64 under Rosetta 2)"
        else
            echo "(Apple Silicon without Rosetta 2: the programs for macos-arm64 only)"
        fi ;;
    *) echo "not a Mac: $(uname -s)/$(uname -m)"; exit 1 ;;
esac
# the examples hello, args, runs: those of Asmonite (../examples) inside its repository, else those of this one
EX=../examples
[ -d "$EX/common" ] || EX=examples

echo "1. the bootstrap with clang (bootstrap.sh): stage A, cbelle for this Mac made by it, the fixed point, the"
echo "   delivered cbelle.exe and cbelle.map"
sh bootstrap/bootstrap.sh cc > "$T/bootstrap.txt" || { cat "$T/bootstrap.txt"; exit 1; }
mv bootstrap/cbelle_new "$T/cbelle"
C="$T/cbelle"

echo "2. that cbelle translates cbelle.c into the delivered bin/cbelle-linux-x64 and its map, bin/cbelle-macos-x64"
echo "   and bin/cbelle-macos-arm64; the delivered ones for this Mac run (arm64 signed) and translate themselves"
"$C" cbelle.c "$T/l6" --target linux-x64 --map "$T/l6.map"
cmp bin/cbelle-linux-x64 "$T/l6"
cmp bin/cbelle-linux-x64.map "$T/l6.map"
for TG in macos-x64 macos-arm64; do
    "$C" cbelle.c "$T/m_$TG" --target $TG
    cmp bin/cbelle-$TG "$T/m_$TG"
done
for TG in $TARGETS; do
    cp bin/cbelle-$TG "$T/delivered_$TG"
    chmod +x "$T/delivered_$TG"
    if [ "$TG" = "macos-arm64" ]; then codesign -f -s - "$T/delivered_$TG" 2> /dev/null; fi
    "$T/delivered_$TG" cbelle.c "$T/d_$TG" --target $TG
    cmp bin/cbelle-$TG "$T/d_$TG"
done
# what VS Code starts: bin/cbelle (on Apple Silicon it signs a copy, bin/cbelle-macos-arm64.signed) and .vscode/run.sh
# (longlong_test.c into out/, signed, run there)
sh bin/cbelle --version | grep -q "^cBelle [0-9]"
rm -f bin/cbelle-macos-arm64.signed
set +e
sh .vscode/run.sh tests/longlong_test.c > "$T/run.txt"; R=$?
set -e
rm -f out/longlong_test
rmdir out 2> /dev/null || true
[ "$R" = "42" ] || { echo ".vscode/run.sh: exit code $R, 42 wanted"; exit 1; }
tr -d '\r' < tests/longlong_test.out | cmp - "$T/run.txt"

# cb <source> <program> [options]: cbelle translates it for target $TG; for macos-arm64 signed (macOS starts it only so)
cb() {
    src=$1
    out=$2
    shift 2
    "$C" "$src" "$out" --target $TG "$@"
    if [ "$TG" = "macos-arm64" ]; then codesign -f -s - "$out" 2> /dev/null; fi
}

for TG in $TARGETS; do
L="-I lib/macos/ -I lib/"
echo "$TG"
echo "3. board_test.c, struct_test.c, stage_a_test.c, locals_test.c, assign_test.c, values_test.c, static_test.c, if_test.c, goto_test.c, misc_test.c, va_test.c, printf_test.c, headers_test.c, pointers_test.c, short_test.c, fields_test.c, small_test.c, matrix_test.c, funcptr_test.c, struct_value_test.c, void_test.c, macro_test.c, struct_init_test.c, nested_test.c, small_c_test.c, schar_test.c, typedef_array_test.c, struct_place_test.c, bits_test.c, offsetof_test.c, gaps_test.c, scope_test.c, setjmp_test.c, pp_test.c, console_test.c, file_test.c, libc_test.c, longlong_test.c, longlong_calls_test.c, mix64_test.c, long_test.c, double_test.c, float_test.c, fp_calls_test.c, fp_layout_test.c, fp_libc_test.c, math_test.c: their .out"
for p in board_test struct_test stage_a_test locals_test assign_test values_test static_test if_test goto_test misc_test va_test printf_test headers_test pointers_test short_test fields_test small_test matrix_test funcptr_test struct_value_test void_test macro_test struct_init_test nested_test small_c_test schar_test typedef_array_test pp_test struct_place_test bits_test offsetof_test gaps_test scope_test; do
    cb tests/$p.c "$T/$p" $L
    "$T/$p" > "$T/$p.txt"
    tr -d '\r' < tests/$p.out | cmp - "$T/$p.txt"
done
cb tests/console_test.c "$T/console_test" $L
rm -rf "$T/ct"
mkdir "$T/ct"
set +e
(cd "$T/ct" && ../console_test one two > ../console_test.txt); R=$?
set -e
[ "$R" = "3" ] || { echo "console_test: exit code $R, 3 wanted"; exit 1; }
tr -d '\r' < tests/console_test.out | cmp - "$T/console_test.txt"
cb tests/file_test.c "$T/file_test" $L
rm -rf "$T/ft"
mkdir "$T/ft"
(cd "$T/ft" && ../file_test 2> /dev/null > ../file_test.txt)
tr -d '\r' < tests/file_test.out | cmp - "$T/file_test.txt"
cb tests/libc_test.c "$T/libc_test" $L
rm -rf "$T/lt"
mkdir "$T/lt"
(cd "$T/lt" && ../libc_test > ../libc_test.txt)
tr -d '\r' < tests/libc_test.out | cmp - "$T/libc_test.txt"
cb tests/longlong_test.c "$T/longlong_test"
set +e
"$T/longlong_test" > "$T/longlong_test.txt"; R=$?
set -e
[ "$R" = "42" ] || { echo "longlong_test: exit code $R, 42 wanted"; exit 1; }
tr -d '\r' < tests/longlong_test.out | cmp - "$T/longlong_test.txt"
cb tests/mix64_test.c "$T/mix64_test" $L > /dev/null
set +e
"$T/mix64_test" > "$T/mix64_test.txt"; R=$?
set -e
[ "$R" = "42" ] || { echo "mix64_test: exit code $R, 42 wanted"; exit 1; }
tr -d '\r' < tests/mix64_test.out | cmp - "$T/mix64_test.txt"
cb tests/long_test.c "$T/long_test" $L
set +e
"$T/long_test" > "$T/long_test.txt"; R=$?
set -e
[ "$R" = "42" ] || { echo "long_test: exit code $R, 42 wanted"; exit 1; }
tr -d '\r' < tests/long_test.out | cmp - "$T/long_test.txt"
# float and double (the output of gcc on Linux; fp_libc_test with the printf, strtod and libm of the system)
for p in double_test float_test fp_calls_test fp_layout_test fp_libc_test math_test; do
    cb tests/$p.c "$T/$p" $L > /dev/null
    set +e
    "$T/$p" > "$T/$p.txt"; R=$?
    set -e
    [ "$R" = "42" ] || { echo "$p: exit code $R, 42 wanted"; exit 1; }
    tr -d '\r' < tests/$p.out | cmp - "$T/$p.txt"
done
cb tests/longlong_calls_test.c "$T/longlong_calls_test" $L
set +e
"$T/longlong_calls_test" > "$T/longlong_calls_test.txt"; R=$?
set -e
[ "$R" = "42" ] || { echo "longlong_calls_test: exit code $R, 42 wanted"; exit 1; }
tr -d '\r' < tests/longlong_calls_test.out | cmp - "$T/longlong_calls_test.txt"

echo "4. the tests of the libraries, malloc_test.c and heap_test.c (lib/macos/malloc.c; 1 GB of heap): the text of"
echo "   their line \"// output:\""
for p in tests/lib/*_test.c tests/malloc_test.c tests/heap_test.c; do
    b=$(basename $p .c)
    cb $p "$T/$b" $L
    want=$(grep '^// output: ' $p | cut -c12- | tr -d '\r')
    got=$("$T/$b" < /dev/null | tail -1)
    [ "$got" = "$want" ] || { echo "$b: '$got', wanted '$want'"; exit 1; }
done

echo "5. the examples of examples/common: the output and exit code of clang (with the console of examples/gcc); those"
echo "   that measure time (millis) translated only; hello, args, runs of $EX/common: their expect-output lines"
for p in examples/common/*.c; do
    b=$(basename $p .c)
    cb $p "$T/ex_$b" $L
    grep -q "millis()" $p && continue
    cc -w -funsigned-char -fwrapv -I examples/gcc -o "$T/cc_$b" $p
    set +e
    rm -f "$T/runs.txt"     # runs counts its starts in it: each one from the start
    (cd "$T" && ./ex_$b < /dev/null > ex_$b.txt); R1=$?
    rm -f "$T/runs.txt"
    (cd "$T" && ./cc_$b < /dev/null > cc_$b.txt); R2=$?
    set -e
    cmp "$T/ex_$b.txt" "$T/cc_$b.txt"
    [ "$R1" = "$R2" ] || { echo "example $b: exit code $R1, clang $R2"; exit 1; }
done
for p in hello args runs; do
    [ -f $EX/common/$p.c ] || continue
    cb $EX/common/$p.c "$T/ax_$p" $L
    want=$(grep '^// expect-output: ' $EX/common/$p.c | cut -c19- | tr -d '\r')
    rm -f "$T/runs.txt"
    got=$(cd "$T" && ./ax_$p < /dev/null)
    [ "$got" = "$want" ] || { echo "example $p: not its expect-output lines"; exit 1; }
done
done

echo "OK ($(wc -l < cbelle.c | tr -d ' ') lines; cbelle for macOS $(wc -c < "$C" | tr -d ' ') bytes)"
