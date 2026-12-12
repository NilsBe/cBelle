# The language

cBelle compiles a subset of C. Every valid cBelle program matches standard C behavior when `int` is 32 bits and `char`
is unsigned (`gcc -funsigned-char`). The top comment of `cbelle.c` defines the authoritative rules; this document
expands on them.

**C++ compatibility.** `cbelle.c`, its libraries, tests, and examples also compile as C++17; g++ builds them without
`-fpermissive`, and `tests/check.sh` checks this. Three habits keep code valid C++:

- Store string literals in `const char *`. cBelle accepts `const` without enforcing it.
- Declare `main` as `int main()` and return an exit status.
- Wrap DLL or libc function declarations in `extern "C"` inside `#ifdef __cplusplus`, which cBelle skips.

The address of a window procedure needs a cast: `wc.lpfnWndProc = (unsigned)WndProc;`. That is valid C++ with 32 bits,
as on Windows.

- **Types:** `int`, `unsigned`, `char`, `short`, `unsigned short`, `char *`, `int *`, `unsigned *`, `short *`,
  `struct name *`. `void` applies to functions that return no value. On 64-bit targets, `long long`, `unsigned long long`, and pointers to them are also available; see
  `long long` below. Every pointer type takes further stars: `char **argv`, `int **pp`, `struct node **link`.
- **Top-level declarations:** `enum { A = 1, B };`, `int x = 5;`, `char *p;`, `int a[10];`, `unsigned u[4];`,
  `char text[80];`, address-initialized pointers, and functions. A pointer can take a literal address directly, such as
  a board peripheral register block: `unsigned *sio = (unsigned *)0xD0000000;`. A single base type can take multiple
  declarators, each with its own `*`: `int a, b = 2, *p, c[4];`. This works at file scope, for locals, in `for`
  initializers, and for `struct` fields (`int x, y;`). The map records each variable.
- **`struct`:** declared at file scope, for example
  `struct node { int value; struct node *next; int counts[3]; char name[8]; };`. Fields may be `int`, `unsigned`,
  pointers (including self-referential `struct` pointers), a single `char` or `short` (`unsigned short`), or arrays
  of `int`, `unsigned`, `char`, `short`, or pointers. The layout is C's: each field on a multiple of its size, the
  `struct` rounded up to its largest field (`struct { char a; short b; int c; }` has 8 bytes,
  `struct { unsigned char r, g, b; }` has 3), so it matches system structures such as `sockaddr_in`. `struct` variables (`struct node g;`) and `struct` arrays
  (`struct node nodes[10];`) exist only at file scope. Elsewhere, use a pointer (`struct node *p`), including for
  parameters and return values. Member access uses `g.value`, `nodes[i].name[j]`, `p->next->value`, or `p[i].value`,
  also behind a call or parentheses (`f()->value`, `(p + 1)->value`, `(p + 1)[i]`), including on the left-hand side
  of `=`. `&g`, `&nodes[i]`, `&p->value`, and `&text[i]` take addresses, and `sizeof(struct node)` yields a
  constant byte size. Board registers can use a `struct` pointer such as
  `struct uart *u = (struct uart *)0x60000000;`.
- **`long`** (also `long int`, `unsigned long`, and the suffixes `L` and `UL`) is an `int` or `unsigned` on the
  targets where C gives it 32 bits: Windows, the 32-bit targets, the boards, and WebAssembly. On `linux-x64`,
  `linux-arm64`, and macOS, C gives `long` 64 bits; there cbelle reports an error (write `int` or `long long`), so
  every target gets the result gcc gives.
- **`short`** (also `short int` and `unsigned short`) has 2 bytes and works as an array element and behind a
  pointer on every target: `short a[10]`, `unsigned short ports[] = {80, 443}`, `short *p`, global and local. A
  `short` reads as an `int` with sign extension, an `unsigned short` with zero extension; a store keeps the low 16
  bits (`a[0] = 70000` stores 4464). `sizeof(short)` is 2. A `short` can also be a `struct` field or a variable on
  its own.
- **`char` and `short` variables** (`char c = 'a';`, `short s;`, `unsigned short u;`) work as locals, globals,
  `static` variables, parameters, and return values on every target. Arithmetic on them is `int` arithmetic, as in
  C; every store narrows the value to 8 or 16 bits (`char c = 300` gives 44, `short s = 40000` gives -25536, `c++` on
  255 gives 0), as do parameters, `return`, and casts (`(char)x`, `(short)x`, `(unsigned short)x`). Such a variable
  occupies a word with zeros above its value; `&c` is a `char *` to its byte (`read(fd, &c, 1)`), and `&s` is a
  `short *`. `sizeof(c)` is 1 and `sizeof(s)` is 2. The debugger shows them. `char` is unsigned (as with
  `-funsigned-char`); `signed char` is not supported.
- **Arrays of more dimensions** (`int m[3][4]`, `short cube[2][3][4]`, `char names[3][8]`, `struct p grid[2][3]`)
  work as globals, locals, and `static` variables on every target. `m[i][j]` is element `i * 4 + j`, and `m[i]` is
  the address of its row (an `int *`). Initializers follow C, with inner braces (`{{1, 2}, {3}}`, the rest of a row
  is 0) or flat; a string fills a row of `char` (`char names[3][8] = {"one", "two"}`), and the first size may be
  left open when values follow (`int m[][2] = {...}`). A parameter `int m[][4]` (or `int m[3][4]`) is a pointer that
  knows the sizes; `int a[]` as a parameter is an `int *`. `sizeof m` gives all elements and `sizeof m[0]` one row.
  Not supported yet: as a `struct` field. The map has all sizes (`i32[3][4]`); the debugger shows the rows
  (`[[1, 2, 3, 4], ...]`) and evaluates `m[1][2]`.
- **`struct` as a value and `union`**: `a = b;`, `*p = *q;`, `a[i] = x;`, and `struct p y = x;` copy the whole
  `struct` (the types must match). `union u { unsigned w; char b[4]; };` places every field at offset 0 and is as
  large as its largest field; otherwise it works like a `struct`. As a parameter (`int f(struct p x)`) the function
  gets a copy; as a return value (`struct p make(int x, int y)`) it gives a `struct`, also in `y = make(1, 2);`,
  `make(1, 2).x`, and `g(make(1, 2))`. Both work only for functions of the program (with a body, without `...`), not
  for pointers to functions.
- **Pointers to functions** (`int (*f)(int, int) = add;`, `typedef int (*op_fn)(int, int);`) work on every target
  as variables, parameters (callbacks such as `sum_map(a, n, twice)`), return values, `struct` fields, and arrays;
  globals also take initializers (`op_fn ops[] = {add, sub};`). Calls are `f(a, b)`, `(*f)(a, b)`, `ops[i](a, b)`,
  and `p->press(x)`. The name of a function (also `&add`) is its address and compares like a pointer (`f == add`,
  `f != 0`). Arguments and types are checked against the signature. Only functions of the program can be pointed
  to, and none with `...`; a function of the libc or a DLL (such as `qsort` with a comparison of the program) is
  not supported.
- **`long long`** is available only on the 64-bit targets: `windows-x64`, `windows-arm64`, `linux-x64`,
  `linux-arm64`, `macos-x64`, and `macos-arm64`.
  Types are `long long`, `unsigned long long` (also `long long int`), `long long *`, and `unsigned long long *`. A local
  takes two frame slots; a global supports 64-bit initializers. They also work as parameters, return values, `struct`
  fields, array elements, and pointer targets. All operators support them, as do conditions and arguments to DLL or libc
  calls, where each 64-bit value passes in its own register (for example `printf("%lld")`). An 8-byte field sits on an
  8-byte boundary inside its `struct`, and the `struct` size rounds up to a multiple of 8, matching Windows and Linux
  layouts such as `CONTEXT`. Integer literals outside 32 bits have type `long long`; in hex, values starting at
  `0x8000000000000000` have type `unsigned long long`. `LL` and `ULL` suffixes force 64-bit types. A 64-bit literal
  works with `long long` and `unsigned long long`, just as a small literal works with `int` and `unsigned`.
  `(long long)i` sign-extends; `(unsigned long long)u` and pointer casts zero-extend; `(int)x` truncates to the low 32
  bits. On 32-bit targets and boards, `long long` is an error because it would require two registers. On x64,
  instructions add the `REX.W` prefix; on ARM64, they set the `sf` bit to pick `x` registers. Conditions normalize to 1
  or 0 via `test rax, rax` or `cmp x0, #0`. `longlong_test.c` tests each operation against gcc.
- **Functions:** declare functions before calling them. A function declaration without a body imports from a DLL:
  `kernel32.dll` as `stdcall` by default, or the DLL named by the nearest preceding `#pragma import <file> [cdecl]`.
  With `cdecl` (such as `msvcrt.dll`), the caller pops stack arguments, and a DLL function may be variadic only
  there: `int printf(char *format, ...);`. C compilers ignore unrecognized `#pragma` lines.
- **Unused functions are left out:** the output contains only the functions `main` reaches (by a call, `&f`, or
  passing `f` as an argument, directly or through other functions), so a library such as `<stdio.h>` costs only what
  the program uses. Every function is still compiled and checked, so an error in an unused function is reported as
  in C. The map lists only the functions in the output.
- **Variadic functions of the program:** after `#include <stdarg.h>` (the only header cbelle knows without a file),
  a function with a body may end its parameters with `...` and read the rest with `va_list`, `va_start(ap, last)`,
  `va_arg(ap, type)`, `va_end(ap)` and `va_copy(to, from)`. `va_arg` takes `int`, `unsigned`, pointers and, on 64-bit
  targets, `long long`. A `va_list` (a `char *`, as gcc has it on x86) may be passed to another function. The
  arguments behind the `...` are evaluated first, from the last one; C leaves the order unspecified. `__stdcall`
  functions and functions at an address (`#pragma at`) cannot be variadic.
- **`printf` on every target:** `#include "printf.c"` after `console.c` adds `printf`, `sprintf`, `snprintf`,
  `vprintf`, `vsprintf` and `vsnprintf` from `lib/printf.c` (written in cBelle, output through `print`). It supports
  `%d %i %u %o %x %X %c %s %p %%`, the flags `-`, `+`, space, `#`, `0`, width and precision (also `*`), the length
  modifiers `hh h l j z t` and, on 64-bit targets, `ll`; not `%f`/`%e`/`%g` (no floating point) or `%n`. `%p`
  prints `0x` and hex digits, `(nil)` for a null pointer, as glibc does.
- **Standard headers:** `#include <name>` is looked up in the `include` subfolder of each `-I` folder, so `-I lib`
  finds the headers of `lib/include`: `stdio.h` (the printf family, `getchar`, `putchar`, `puts`, `EOF`), `stdlib.h`
  (`exit`, `abs`, `atoi`, `rand`, `srand`, and `malloc`/`calloc`/`realloc`/`free` except on boards), `string.h`
  (the str and mem functions, with `char *` instead of `void *` and `int` lengths), `ctype.h`, `stddef.h`,
  `stdbool.h` and `limits.h`. A header, and every file it includes, is read only once; a repeated include is
  skipped, as include guards would do. Including one of the program's own files twice is still an error.
- **Windows callbacks and subsystems (all four Windows targets):** functions called by Windows, such as window
  procedures, use `__stdcall`:
  `int __stdcall WndProc(unsigned hwnd, unsigned message, unsigned wparam, unsigned lparam) { ... }`. On x86 Windows,
  the caller pushes arguments right to left and the callee cleans up 16 bytes with `ret 16`. On x64, arguments arrive in
  rcx, rdx, r8, and r9, and the callee spills them into the caller's home space above the return address, restores rbx,
  and returns a sign-extended value in rax. On ARM64, arguments arrive in x0 .. x7, spill onto the stack ahead of the
  frame, and return sign-extended in x0. On ARM32, arguments arrive in r0 .. r3, spill below other saves via
  `push {r0-r3}`, restore r5, and pop the 16 bytes on return. Naming the function gives its address as `unsigned`
  (`wc.lpfnWndProc = WndProc;`); The program does not call it directly; that goes through `CallWindowProcA`.
  `#pragma subsystem windows` builds a GUI subsystem EXE that starts without a console. `tests/callback.c` tests this.
  On x64 and ARM64, Windows structs contain 8-byte fields; the example defines `WNDCLASS` with explicit high-half words
  under `#ifdef _WIN64`.
- **Building a DLL (all four Windows targets):** `#pragma dll` or `--dll` turns the output into a DLL, named after the
  source with `.dll` when no output name is given. `#pragma export` above a function adds it to the export table under
  its name. Exported functions must be `__stdcall`, the Windows API convention, so any language that calls Windows can
  call them (Delphi: `stdcall; external 'name.dll'`). They need a body and cannot be called from inside the DLL. A DLL
  has no `main`; its DllMain entry only initialises pointers that have a value. The preferred base is 0x10000000, and
  base relocations (x86, ARM32 with Thumb code) let Windows move the DLL when that address is taken. On x64 and ARM64
  the code is PC-relative and needs no relocations (ARM64 asks for base 0x180000000 with dynamic base, which Windows
  requires there, and Windows maps it low), but the DLL must load below 2 GB (DllMain refuses otherwise) and
  pointers passed by the caller must be below 2 GB too, as in a cBelle exe or any caller that is not large address
  aware. See `examples/dll/textlib.c` with its callers `usetext.c` and `usetext.dpr` (Delphi 7); `tests/dll_test.c`,
  `dll_other.c` and `dll_use.c` test it.
- **32-bit Windows on ARM:** `--target windows-arm` or `#pragma target windows-arm` emits an ARMNT (PE32) EXE containing
  the Thumb code used on Picos. Windows on ARM may load it at any base address, so every address word in code has a base
  relocation entry for the loader. DLL calls follow the Arm ABI (r0 .. r3, remaining arguments on the stack, 8-byte
  aligned sp), with `stdcall` and `cdecl` identical. Intra-function branches use Thumb-2 `b.w` so debuggers do not
  confuse branches with `bl` calls. This target runs on Windows 10 on ARM; Windows 11 starting with 24H2 drops 32-bit
  ARM execution.
- **Windows on ARM64:** `--target windows-arm64` or `#pragma target windows-arm64` emits an ARM64 (PE32+) EXE. `int` and
  pointers stay 32 bits. The image omits large-address-aware flags so Windows keeps the program, stack, and heap below 2
  GB. DLL arguments pass in x0 .. x7 and from the ninth argument on the stack, sign-extended to 64 bits. Each stack slot
  occupies 16 bytes and keeps sp 16-byte aligned. Map addresses are relative to the EXE base because Windows can
  relocate the image.
- **Windows x64:** `--target windows-x64` or `#pragma target windows-x64` emits an x64 (PE32+) EXE under the same 32-bit
  `int` and pointer model below 2 GB. It reuses x86 encodings where byte meanings match on x64, uses 8-byte stack slots,
  and addresses globals, strings, and the import table relative to `rip`. DLL calls follow Windows x64 conventions: rcx,
  rdx, r8, and r9, then stack arguments from the fifth onward above 32 bytes of shadow space, with 16-byte rsp alignment
  at the call and 64-bit sign extension. Map addresses are relative to the EXE base.
- **Linux:** `--target linux-x86`, `linux-x64`, `linux-arm`, and `linux-arm64` (or `#pragma target ...`) emit an ELF
  dynamically linked against libc. A bodyless function declaration imports from `libc.so.6` by default (for example `int
  printf(char *format, ...);`). `#pragma import libm.so.6` selects another shared library; `.dll` names are rejected on
  Linux. Imported functions use `cdecl`. Startup calls libc `exit` so buffered `printf` output flushes to files and
  pipes. `linux-x86` emits 32-bit x86 code and requires a 32-bit libc on 64-bit hosts (`libc6:i386` on Debian and
  Ubuntu). `linux-arm` emits Thumb code (`armhf`) for Raspberry Pi boards starting from Pi Zero, switching from ARM to
  Thumb at the entry point. `linux-x64` and `linux-arm64` reuse the `windows-x64` and `windows-arm64` code generation
  models inside 64-bit ELFs while keeping `int` and pointers at 32 bits. The image sits at fixed base address 0x400000
  and calls `mallopt(M_MMAP_MAX, 0)` at startup so `malloc` allocates from the heap right after the image, staying below
  2 GB with roughly 1 GB of headroom. The system's stack and the libc sit above 4 GB, so the program starts on a stack
  of its own: 8 MB inside the image between code and data, below 2 GB. libc calls follow System V on x64 (rdi, rsi, rdx,
  rcx, r8, r9, `al` = 0) and AAPCS64 on ARM64 (x0 .. x7 as on Windows). On ARM64, cBelle requests a mapping below 2 GB
  via `mmap` because `MAP_32BIT` does not exist there; this has only been tested under `qemu-aarch64`, not on physical
  ARM64 Linux hardware. libc functions returning pointers into library data or the stack, such as `getenv` or
  `strerror`, do not fit this model. Programs get the console helpers with `#include "console.c"` and `-I lib/linux -I
  lib`. Asmonite runs and debugs these binaries in WSL under qemu. cBelle also runs on Linux: `cbelle cbelle.c
  cbelle_linux --target linux-x86` produces a self-compiling cBelle binary there, and `linux-x64`, `linux-arm`, and
  `linux-arm64` work similarly. `cbelle.c` uses `#ifdef` to switch between `kernel32.dll` and libc support. On ARM,
  intra-function jumps use `bl` (range ±4 MB) because Thumb-1 `b` only reaches ±2 KB.
- **macOS:** `--target macos-x64` writes a Mach-O for x86_64 macOS (Intel) linked against libSystem by dyld; code
  and calls match `linux-x64` at fixed base address 0x400000. `--target macos-arm64` writes one for Apple Silicon:
  the code of `linux-arm64`, but a pointer is a 32-bit offset from the start of the program, which `x28` holds,
  because macOS keeps the bottom 4 GB of an arm64 process free; macOS starts it only signed (`codesign -s -`).
  libSystem calls returning pointers of their own, such as `malloc`, `fopen`, or `getenv`, do not fit; `#include
  "malloc.c"` gives `malloc`, `calloc`, `realloc`, and `free` from a heap of the program instead (and those of the C
  library on Windows and Linux). Pass `-I lib/macos -I lib` for console functions. cBelle compiles itself on macOS as
  well; see [targets](targets.md#macos).
- **Boards:** `--target` or `#pragma target` selects `pico`, `pico2`, `esp32`, `esp32s3`, `esp32c3`, `esp32s31`,
  `windows-x86`, `windows-x64`, `windows-arm`, `windows-arm64`, `linux-x86`, `linux-x64`, `linux-arm`, `linux-arm64`,
  `macos-x64`, or `macos-arm64`. Boards have no DLLs. `#pragma at <address>` before a bodyless function declaration
  binds it to that address, such as `#pragma at 0x20039E20` before `void put_char(int c);` on Pico. Board addresses
  live in `lib/<board>/console.c` and are included via `#include "console.c"`.
- **Value macros (`#define`):** `#define PORT 23457`, `#define NAME "asmodbg"`, `#define MASK (A | B)`. From that point
  on, the name expands to its replacement tokens as in C. Parentheses are not added automatically: `#define N 1 + 2`
  makes `N * 3` evaluate to 7. Replacement lists can reference earlier value macros, and adjacent string literals
  concatenate. The definition runs to end of line or `//`, skipping `/* */` comments on the line. Function-like macros
  and `#undef` are not supported. Repeating the exact same `#define` is allowed; changing the value for an existing name
  is an error. Value macros add no runtime overhead because token expansion happens in the lexer.
- **`const` and `static`:** `const` is ignored in forms like `const char *p`, `char *const p`, and `(const char *)x`
  without write checking. `inline`, `register`, and `volatile` are ignored as well: they are hints to an optimizing
  compiler, and cbelle reads and writes every access as written (`volatile unsigned *reg` on board registers works).
  `static` on globals or functions is ignored because cBelle programs are single C files.
  `static` inside a function keeps its value between calls, as in C: `static int calls = 0;` is a global variable
  named like a local of its block, initialized once from a constant in the data. All global types work, including
  arrays with values, buffers and `struct`s; the address stays valid after `return`. The map lists it as a global, so
  the debugger shows the first of two equally named statics of different functions for both.
- **`typedef`** is allowed at top level: `typedef unsigned DWORD, *LPDWORD;`, `typedef unsigned char BYTE;`,
  `typedef char *LPSTR;`, `typedef struct node NODE;`, `typedef struct node { ... } NODE;`. An unnamed struct in
  `typedef struct { int x, y; } POINT;` receives the name `POINT`, including in the map. Typedef names work in
  declarations, parameters, return types, casts like `(DWORD)x`, and `sizeof(POINT)`. Chained typedefs (`typedef DWORD
  WORD32;`) and identical redefinitions are allowed. Typedefs of arrays or functions are not supported; `LPSTR *p` is a
  pointer to a pointer. The map records the underlying type (such as `unsigned` rather than `DWORD`).
  `unsigned char` matches `char`, which is unsigned in cBelle.
- **Conditional compilation:** `#define NAME` (without value), `#ifdef NAME`, `#ifndef NAME`, `#if` and `#elif`
  with a condition, `#else`, and `#endif`, including nested blocks. Conditions use C's integer operators, numbers,
  character constants, `defined(NAME)` and `defined NAME`; value macros expand in place, cBelle's predefined names are
  1 and unknown names 0. Arithmetic is 32-bit `int` (C uses `intmax_t`), and `&&`, `||` and `?:` short-circuit. Skipped branches are not tokenized or parsed (so `#include` or `#pragma` inside them are
  skipped), though line numbers still increment. Each `#ifdef` must close with `#endif` in the same file. cBelle
  predefines `__CBELLE__`, standard system macros (`_WIN32`, `_WIN64`, `__linux__`, `__i386__`, `__x86_64__`,
  `__aarch64__`, `__arm__` for ARM Linux and Picos, `__xtensa__`, `__riscv`), and `CBELLE_` plus the uppercase target
  name (such as `CBELLE_WINDOWS_X86`, `CBELLE_LINUX_ARM`, `CBELLE_PICO2`, `CBELLE_ESP32S3`). Place `#pragma target`
  before the first `#ifdef`.
- **Statements:** blocks, `if`/`else`, `while`, `do ... while`, `for`, `switch` with `case` and `default`, `break`,
  `continue`, `return`, and `goto` to a label of the same function (`goto fail;` ... `fail: return -1;`; a label stands
  in front of a statement and has a name space of its own). `for` initializers and steps allow comma-separated lists:
  `for (i = 0, j = n; i < j; i++, j--)`. Local declarations may include initializers. Assignments (`=`, `+=`, and other
  compound operators) and `++`/`--` work on variables, elements `p[i]`, fields `p->f`, and dereferences `*p` (including
  `(*p)++`). Function calls can also stand as statements. Several of them may be joined with commas (`a = 1, b = 2;`).
- **Expressions:** `?:`, `|| && | ^ & == != < <= > >= << >> + - * / %`, unary `- ~ ! & *`, casts `(int)`, `(unsigned)`,
  `(char *)`, `(int *)`, `(unsigned *)`, `(struct name *)`, calls, indexing, member access (`.` and `->`),
  `sizeof(type)`, `sizeof x`, decimal and hex literals, `'c'`, and `"text"`. `*p` behaves like `p[0]` in both semantics
  and generated code. Dereferencing a `struct name *` with `*p` is an error (use `p->field`). Assignments and `++` /
  `--` are expressions as in C: `a = b = 0`, `if ((p = f()) != 0)`, `while ((c = s[i]) != 0)`, `p[n++] = c`, `*p++ = c`,
  `c = *p++`, `++x`; `x++` yields the old value. An expression alone is a statement only as an assignment or a call.
  The comma operator works as in C: `while (c = next(), c != 0)`, `x = (a++, a * 2)`; the left side runs first and the
  value is the right one. In call arguments and array values the comma separates items. Escapes follow C:
  `\n \r \t \a \b \f \v \0 \\ \' \" \?`, octal with up to three digits (`\012`, at most `\377`), and `\x` with two
  hex digits.
  Adjacent string literals concatenate as in C (`"abc"` `"def"`), across lines and around comments. A trailing `\` at
  line end inside a string is rejected rather than joining lines as in C.
- **Pointers:** `p + n`, `p - n`, `p += n`, and `p++` advance in element units: 4 bytes for `int *`, the `struct` byte
  size for `struct name *`, and 1 byte for `char *`. `p - q` on pointers of the same type yields the element count
  between them, and `<`, `==`, and other relational/equality operators compare pointers of the same type.
- **Pointers to pointers and arrays of pointers:** `char **argv`, `int **pp`, `struct node **link`, `char ***p` work
  as variables, parameters, return types, fields, and casts. `&p` of a pointer yields a pointer to it (`swap(&x, &y)`
  with `int **`); `*pp` and `pp[i]` are pointers again, and `p[i][j]` is a character. An array of pointers takes
  4 bytes per element: `char *names[10];` at file scope, as a local, and as a field, also initialized with strings
  (`char *words[] = {"pear", "fig"};`). File scope also accepts `char *msg = "hi";`: `main` stores the string
  addresses at its start (as `words[0] = "pear";` would), so every back end resolves them as it does in code. A
  `static` pointer inside a function takes no string yet.
- **`int main(int argc, char **argv)`:** works on every target with `#include "console.c"`. `argv[0]` is the program
  name (empty on a board), followed by the words of `args()` (text in `"..."` forms one word), and `argv[argc]` is 0.
  cbelle keeps `argc` and `argv` in the frame of `main` and calls the library's `con_main_args(&argc)` at its start.
  On Linux, macOS, and WebAssembly, `args()` joins the arguments with blanks, so an argument containing a blank
  becomes two.
- **`sizeof x`:** returns the byte size of a variable and its postfix chain, matching C: `char text[80]` is 80 and
  `int a[10]` is 40, including arrays inside a `struct`. `sizeof p[0]` and `sizeof *p` yield the element size,
  `sizeof p->name` yields the field size, and a pointer yields the pointee `struct` size. The operand is not evaluated
  and emits no code.
- **Omitted features:** preprocessor directives other than `#include`, `#define`, conditionals, and `#pragma import`,
  `target`, `at`, and `subsystem`; function-like macros, `#undef`; typedefs for arrays or functions;
  `sizeof` on expressions like `sizeof(a + 1)`;
  floating point; `= { ... }` for a `struct`.
- **Local arrays and structs, `&x`:** a function can have `char buf[80]`, `int a[n]`, `long long a[n]`,
  `struct node s` and `struct node a[n]` (`n` a constant). The name of an array is the address of its first element,
  as in C; a local `struct` takes `.` and `&s`. A `struct` gets its values one by one (no `= { ... }` for it yet),
  and an array or a `struct` is not assigned as a whole.
- **Arrays with values:** `int t[] = {1, 2, 3};` (the size from the values), `unsigned m[4] = {0xFF};` (the rest is
  0), `char s[] = "abc";` (4 elements with the 0), `char s[3] = "abc";` (without the 0, as in C),
  `char d[] = {'a', 'b', 0};`, `long long v[] = {1, -2};`; a trailing comma is allowed. A global array takes
  constants; its values lie in the data of the file. A local array gets its values each time its declaration runs;
  `int`, `unsigned` and `long long` take any expressions (`int p[2] = {a, b + 1};`), `char` constants and strings. `&x` gives the address of a local, a parameter or a global variable
  (`swap(&a, &b)`); `&p` of a pointer is a pointer to a pointer. On Windows a frame larger than a
  page is touched page by page at the start of the function, as `__chkstk` does.
- **`int` with `unsigned`:** they mix as in C: the `int` becomes an `unsigned` (the same 32 bits), in an operation,
  an assignment, an argument, a `return` and `?:`. Where that changes the result, cbelle warns and translates the
  program anyway (exit code 0): at `<`, `<=`, `>`, `>=`, `/` and `%`, where `-1` counts as 4294967295
  (`file.c(12): warning: <: int with unsigned: compared as unsigned (...)`). A cast says which is meant:
  `(int)u < i`. `==`, `!=`, `+`, `-`, `*`, `&`, `|`, `^` give the same bits either way and stay silent.
- **Stricter rules than C:**
  - `long long` requires a cast to mix with `int`, `unsigned`, or `unsigned long long`.
    `long` is `int` where C gives it 32 bits; on `linux-x64`, `linux-arm64`, and macOS (64 bits in C) it is an error;
    write `int` or `long long`.
  - A local variable cannot share a name with any top-level symbol or with an in-scope local variable.
  - Pointer arithmetic requires the pointer first and an `int` or `unsigned` operand (`p + n`, `p - n`, `p += n`,
    `p++`, `p - q` for matching pointer types). `n + p` is an error.
  - Both branches of `?:` must have matching types (`int` with `unsigned` gives `unsigned`). Literals fit `int` and
    `unsigned`, and `0` fits pointers. A literal
    on the left of `:` next to `long long` on the right needs a cast: `c ? (long long)1 : x`.
  - Array subscripts must be `int` or `unsigned`, including for `long long` (`p[(int)i]`). `switch` rejects `long long`.
  - A `struct` must be declared before use, though a field may point to its own `struct` type.
  - Decimal literals above 2147483647 are rejected (above 9223372036854775807 without `ULL` on 64-bit targets). Leading
    zeros on numbers are rejected instead of being parsed as octal.
  - Hex literals from `0x80000000` upward have type `unsigned` as in C, as do literals with `u` or `U` (`0xCCu`,
    `3000000000u`). On 64-bit targets, values above 32 bits have type `unsigned long long`. `L` and `UL` work where
    `long` has 32 bits.
  - `\x` takes exactly two hex digits (C takes any number, so `\x41B` would be one character there).

## Known limitations

- `sizeof` has type `int` in cBelle rather than `unsigned` (`size_t`) as in C, so `-1 < sizeof x` is false in C and true
  in cBelle.
- A non-`void` function reaching its end without `return` is not diagnosed.
- A variable declaration as an unbraced `if` or `while` body (`if (x) int y = 1;`) is accepted, though invalid in C (it
  is an error with `do`).
- Missing symbols in `kernel32.dll` (or libc on Linux) for bodyless declarations only fail when loading the executable.
- Bodyless declarations are imported even when unused.
- Fixed limits apply: command line (16 arguments, 4096 characters), file paths (1024 characters), and diagnostic text
  (1024 characters).
- Constant expressions do not check for overflow; `INT_MIN / -1` triggers a division error during compilation.
