#!/bin/sh
# The check of cbelle on a Mac (with the Command Line Tools: xcode-select --install): with Intel, or with Apple
# Silicon and Rosetta 2 (softwareupdate --install-rosetta), which runs the programs for macos-x64. The bootstrap with
# clang, the fixed point, and the programs for macos-x64 with their expected output.
# It ends with "OK" and exit code 0, or stops at the first step that fails.
set -e
cd "$(dirname "$0")/.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
case "$(uname -s)/$(uname -m)" in
    Darwin/x86_64) ;;
    Darwin/arm64)
        arch -x86_64 /usr/bin/true 2> /dev/null || { echo "Apple Silicon without Rosetta 2"; exit 1; }
        echo "(Apple Silicon: the programs for macos-x64 run under Rosetta 2)" ;;
    *) echo "not a Mac: $(uname -s)/$(uname -m)"; exit 1 ;;
esac
# the examples hello, args, runs: those of Asmonite (../examples) inside its repository, else those of this one
EX=../examples
[ -d "$EX/common" ] || EX=examples
L="--target macos-x64 -I lib/macos/ -I lib/"

echo "1. the bootstrap with clang (bootstrap.sh): stage A, cbelle for macos-x64 made by it, the fixed point, the"
echo "   delivered cbelle.exe and cbelle.map"
sh bootstrap/bootstrap.sh cc > "$T/bootstrap.txt" || { cat "$T/bootstrap.txt"; exit 1; }
mv bootstrap/cbelle_new "$T/cbelle"
C="$T/cbelle"

echo "2. that cbelle translates cbelle.c for Linux x64 into the delivered bin/cbelle and its map"
"$C" cbelle.c "$T/l6" --target linux-x64 --map "$T/l6.map"
cmp bin/cbelle "$T/l6"
cmp bin/cbelle_linux.map "$T/l6.map"

echo "3. board_test.c, struct_test.c, console_test.c, longlong_test.c: their .out"
for p in board_test struct_test; do
    "$C" tests/$p.c "$T/$p" $L
    "$T/$p" > "$T/$p.txt"
    tr -d '\r' < tests/$p.out | cmp - "$T/$p.txt"
done
"$C" tests/console_test.c "$T/console_test" $L
mkdir "$T/ct"
set +e
(cd "$T/ct" && ../console_test one two > ../console_test.txt); R=$?
set -e
[ "$R" = "3" ] || { echo "console_test: exit code $R, 3 wanted"; exit 1; }
tr -d '\r' < tests/console_test.out | cmp - "$T/console_test.txt"
"$C" tests/longlong_test.c "$T/longlong_test" --target macos-x64
set +e
"$T/longlong_test" > "$T/longlong_test.txt"; R=$?
set -e
[ "$R" = "42" ] || { echo "longlong_test: exit code $R, 42 wanted"; exit 1; }
tr -d '\r' < tests/longlong_test.out | cmp - "$T/longlong_test.txt"

echo "4. the tests of the libraries: the text of their line \"// output:\""
for p in tests/lib/*_test.c; do
    b=$(basename $p .c)
    "$C" $p "$T/$b" $L
    want=$(grep '^// output: ' $p | cut -c12- | tr -d '\r')
    got=$("$T/$b" < /dev/null | tail -1)
    [ "$got" = "$want" ] || { echo "$b: '$got', wanted '$want'"; exit 1; }
done

echo "5. the examples of examples/common: the output and exit code of clang (with the console of examples/gcc); those"
echo "   that measure time (millis) translated only; hello, args, runs of $EX/common: their expect-output lines"
for p in examples/common/*.c; do
    b=$(basename $p .c)
    "$C" $p "$T/ex_$b" $L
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
    "$C" $EX/common/$p.c "$T/ax_$p" $L
    want=$(grep '^// expect-output: ' $EX/common/$p.c | cut -c19- | tr -d '\r')
    rm -f "$T/runs.txt"
    got=$(cd "$T" && ./ax_$p < /dev/null)
    [ "$got" = "$want" ] || { echo "example $p: not its expect-output lines"; exit 1; }
done

echo "OK ($(wc -l < cbelle.c | tr -d ' ') lines; cbelle for macOS $(wc -c < "$C" | tr -d ' ') bytes)"
