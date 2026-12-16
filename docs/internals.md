# Inside cbelle.c

The compiler sits in one file, `cbelle.c`, at roughly 16,700 lines. Its top comment documents the supported C subset and
lists the file sections. Groups start with `// ========== NAME ==========`, and sections start with
`// ---------- name ----------`.

| Group | Section | Contents |
|---|---|---|
| FRONT END | the system | host OS calls used by cBelle itself (`sys_...`): console, files, memory, CLI arguments, exit over `kernel32.dll`; `#ifdef` selects libc calls for Linux builds |
|  | text helpers | string and number formatting helpers |
|  | output | `fail`, `file_error`, and table growth checks (`ensure_room...`) |
|  | tokens and types | token list (`toks`), type tags (`TY_...`), diagnostic texts (`msg_...`, `err_...`) |
|  | structs | `struct` definitions (`sdefs`, `fdefs`) and `typedef` names |
|  | command line | argument parsing and source file reading |
|  | lexer and preprocessor | tokenization plus `#include`, `#define`, `#ifdef`, `#pragma`; the conditions of `#if` and `#elif`; macros with parameters |
|  | symbols | first pass: top-level declarations in the symbol table; constant expressions; floating-point constants folded as gcc folds them |
| CODE GENERATION | code buffer | emitted bytes, labels, fixups; code and data placement per target |
|  | shared back-end helpers | jump kinds (`JUMP_...`), conditions (`CC_...`), 64-bit values (`wide`) |
|  | back end Thumb | Pico, Pico 2, Linux ARM, 32-bit Windows on ARM |
|  | back end Xtensa | ESP32, ESP32-S3 |
|  | back end RISC-V | ESP32-C3, ESP32-S31 |
|  | back end WebAssembly | `wasm32-wasi` |
|  | back end A64 | Windows on ARM64, Linux ARM64, macOS on Apple Silicon |
|  | back end x64 | Windows x64, Linux x64, macOS on Intel (System V calls to libc) |
|  | operations | `emit_...` routines called by the parser; dispatch by target and call the back end, with x86 emitted inline here |
|  | map | line numbers, locals, and globals for the debugger |
| PARSER | expressions | second pass: evaluates an expression into `eax` (or r0, a2, a0, x0 on other targets) and returns its type |
|  | statements | declarations, assignments, `if`, `while`, `do`, `for`, `switch`, `return` |
|  | functions | function bodies and stack frames |
| OUTPUT | file | shared output helpers; PE (Windows) with a DLL's export table; ELF (Linux); Mach-O (macOS); board images; the WebAssembly module |
|  | writing, main | writes output and map files; top-level driver order |

## Two passes

1. **First pass** scans top-level declarations: every function signature, global variable, `struct`, `enum`, and
   `typedef`. A function may be called before its body appears, provided a declaration precedes the call.
2. **Second pass** parses each function body and emits machine code directly. There is no syntax tree and no
   intermediate representation. The parser calls `emit_*` functions (`emit_load_local`, `emit_operator`, `emit_call`,
   and so on), and each call writes target machine bytes.

## Design choices

- **Stack-oriented expression evaluation.** Each expression leaves its value in `eax` (or r0, a2, a0, x0 on other
  targets). A left operand waiting on a right operand is pushed onto the stack. There is no optimizer, only short
  peephole shortcuts that never cross a label: a literal or variable on the right can be used directly (`add eax, 5`,
  `cmp eax, [x]`); conditional jumps branch directly on flags; `/` and `%` by a power of two turn into shifts; x86 and
  x64 zero `eax` with `xor eax, eax`; `x++` or `x += n` on a variable emits a single memory instruction.
- **Types are numbers.** A type is an `int` code (`TY_...`): `TY_I32`, `TY_PCHAR` (`char *`), `TY_PINT`
  (`int *`), and so on; `TY_SPTR + n` is a pointer to struct n, `TY_SVAL + n` struct n itself. The parser asks about a
  type only through a few functions: `is_pointer`, `is_struct_ptr`, `is_struct_val`, `has_struct`, `struct_of` (the
  number n), `struct_ptr` and `struct_val` (the codes for struct n), `pointed_to` (what `*p` gives) and
  `element_size`. A type needs no memory and the checks stay cheap; a new kind of type (such as `char **`) changes
  these functions, not the parser.
- **Only reached functions.** Before the second pass, `mark_reached` walks from `main` through the bodies and marks
  every function whose name appears in a reached body (a small hash table of the names keeps it fast). An unreached
  function is still compiled, so its errors are reported, and `compile_unreached` then takes back its code, fixups,
  strings, map records and (WebAssembly) its function entry. No code moves, so this works the same on every back end.
- **Table growth without a separate capacity field.** `ensure_room(p, n, size)` doubles a table to `2n + 1` entries
  whenever `n` is 0 or a power of two, growing one item at a time. Every table is an array of `struct` records: tokens,
  symbols, locals, fixups, literals, strings, and imports.
- **Fixups.** Addresses not yet known (forward jumps, functions, globals, strings, DLL imports) are recorded as fixups
  and patched during final file layout once all offsets are set.
- **Calling conventions.** Callers push arguments left to right and pop them after calling a cBelle function. For system
  calls, each back end moves arguments from the stack into the required registers: `x64_call`, `sysv_call`, `a64_call`,
  `thumb_libc_call`, `elf_call`.
- **Stack frames.** Functions start with `push ebp; mov ebp, esp; sub esp, n`, patching `n` once the frame size is known
  at function end. A local variable goes out of scope at block end, and a later block with the same name and type reuses
  that slot so the map records each local once.
- **`for` loops.** Code layout runs: init, jump to condition, step, condition, body, jump back to step. The condition's
  tokens are parsed twice for this, and the loop branches back once per iteration.
- **Imports.** Every function declared without a body that the generated code calls (a declaration alone, like most of
  `<windows.h>`, is not) is imported from `kernel32.dll`, from the DLL set by `#pragma import` above it, or from the
  shared library on Linux. ELFs include a loader-filled slot per import, and generated code calls through that slot just
  like Windows without code relocations.

## Test suite

| Test target | Scope |
|---|---|
| `tests/check.sh`, `tests/check.cmd` | fixed point (`bin/cbelle.exe`, `bin/cbelle-linux-x64` and `bin/cbelle-macos-*` match source build), `test.c` compared against gcc, negative tests, target test binaries (with emulators and qemu as needed), and bootstrap builds with other C compilers |
| `tests/check_macos.sh` | on macOS: clang bootstrap, fixed point, test binaries, library tests, `malloc_test.c`, `heap_test.c`, and the examples, for `macos-arm64` on Apple Silicon (signed) and `macos-x64` on Intel or under Rosetta 2 |
| `tests/test.c` (plus `struct_test.c`, `longlong_test.c`, and others) | language operators, statements, and types compared against gcc |
| `tests/errors/*.c` | 363 invalid programs, each checked for its diagnostic (`file(line): text`) by `tests/check.cmd` |
| `tests/examples_check.py` | runs examples across back ends and compares output against gcc |
| `tools/`: `a64_emu.py`, `pico_emu.py`, `esp32_emu.py`, `riscv_emu.py`, `x86emu.c` | emulators for ARM64 Windows, boards, and x86 Windows so tests run without target hardware |
