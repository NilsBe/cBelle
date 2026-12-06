#!/bin/sh
# The tasks of VS Code (.vscode/tasks.json) on Linux and macOS: cbelle translates one C file for this system into
# out/<name> and runs it there (in out/, so that files a program writes land there). An error of cbelle reads
# "file(line): message"; the task shows it in the Problems view and marks the line.
#
#   sh .vscode/run.sh <file.c>
set -e
cd "$(dirname "$0")/.."
SRC=$1
NAME=$(basename "$SRC" .c)
case "$(uname -s)/$(uname -m)" in
    Linux/x86_64) TARGET=linux-x64; SYS=linux ;;
    Darwin/x86_64) TARGET=macos-x64; SYS=macos ;;
    Darwin/arm64) TARGET=macos-arm64; SYS=macos ;;
    *)
        echo "bin/ has no cbelle for $(uname -s) on $(uname -m); build one with: sh bootstrap/bootstrap.sh" >&2
        exit 1 ;;
esac
mkdir -p out
sh bin/cbelle "$SRC" "out/$NAME" --target $TARGET -I lib/$SYS -I lib
# macOS on Apple Silicon starts a program only signed
if [ "$TARGET" = "macos-arm64" ]; then codesign -f -s - "out/$NAME" 2> /dev/null; fi
cd out
exec "./$NAME"
