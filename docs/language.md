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
  `struct name *`. `void` applies to functions that return no value; `void *` is described below. On x86, x64, ARM64 and
  WebAssembly, `long long`, `unsigned long long`, `float`, `double`, and pointers to them are also available; see
  `long long` and `float` below. Every pointer type takes further stars: `char **argv`, `int **pp`, `struct node
  **link`.
- **Top-level declarations:** `enum { A = 1, B };`, `enum color { RED, GREEN } c;` (an `enum` type is an `int`: also
  `enum color` for locals, parameters, return values and fields, `typedef enum { ... } kind;`), `int x = 5;`,
  `char *p;`, `int a[10];`, `unsigned u[4];`, `char text[80];`, address-initialized pointers, and functions. A pointer
  can take a literal address directly, such as a board peripheral register block:
  `unsigned *sio = (unsigned *)0xD0000000;`. A single base type can take multiple declarators, each with its own `*`:
  `int a, b = 2, *p, c[4];`. This works at file scope, for locals, in `for` initializers, and for `struct` fields
  (`int x, y;`). The map records each variable.
- **`struct`:** declared at file scope, for example
  `struct node { int value; struct node *next; int counts[3]; char name[8]; };`. Fields may be `int`, `unsigned`,
  pointers (including self-referential `struct` pointers), a single `char` or `short` (`unsigned short`), another
  `struct` (`struct rect { struct point a, b; };`, then `r.a.x`, `p->a.x`, `&r.a`), or arrays of `int`, `unsigned`,
  `char`, `short`, pointers, or structs. The layout is C's: each field on a multiple of its alignment, the `struct`
  rounded up to its largest field (`struct { char a; short b; int c; }` has 8 bytes, `struct { unsigned char r, g, b; }`
  has 3), so it matches system structures such as `sockaddr_in`. `struct` variables (`struct node g;`) and `struct`
  arrays (`struct node nodes[10];`) exist at file scope and as locals, on every target; a `struct` is also passed and
  returned by value. Member access uses `g.value`, `nodes[i].name[j]`, `p->next->value`, or `p[i].value`, also behind a
  call or parentheses (`f()->value`, `(p + 1)->value`, `(p + 1)[i]`, `(*p).value`, `(r.pt1).x`), including on the
  left-hand side of `=`; a parameter `struct key tab[]` is a pointer, as `struct key *tab`. `&g`,
  `&nodes[i]`, `&p->value`, and `&text[i]` take addresses, and `sizeof(struct node)` yields a constant byte size. Board
  registers can use a `struct` pointer such as `struct uart *u = (struct uart *)0x60000000;`.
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
  `-funsigned-char`); `signed char` (and `int8_t` of `<stdint.h>`) is a byte with a sign, as a variable, pointer,
  array, field and cast (`(signed char)200` is -56); `signed int`, `signed short` and plain `signed` work too.
- **Arrays of more dimensions** (`int m[3][4]`, `short cube[2][3][4]`, `char names[3][8]`, `struct p grid[2][3]`) work
  as globals, locals, and `static` variables on every target. `m[i][j]` is element `i * 4 + j`, and `m[i]` is the
  address of its row (an `int *`). Initializers follow C, with inner braces (`{{1, 2}, {3}}`, the rest of a row is 0) or
  flat; a string fills a row of `char` (`char names[3][8] = {"one", "two"}`), and the first size may be left open when
  values follow (`int m[][2] = {...}`). A parameter `int m[][4]` (or `int m[3][4]`) is a pointer that knows the sizes;
  `int a[]` as a parameter is an `int *`. `sizeof m` gives all elements and `sizeof m[0]` one row. The name alone is a
  pointer to its rows, as in C: `m + 2` steps over two rows, `*(m + 2)` is row 2, so `*(*(m + 2) + 3)` is `m[2][3]` (K&R
  5.9); `&m[1]` points to a row, `&a` of an array to the whole array. Not supported yet: as a `struct` field. The map
  has all sizes (`i32[3][4]`); the debugger shows the rows (`[[1, 2, 3, 4], ...]`) and evaluates `m[1][2]`.
- **`struct` as a value and `union`**: `a = b;`, `*p = *q;`, `a[i] = x;`, and `struct p y = x;` copy the whole
  `struct` (the types must match). `union u { unsigned w; char b[4]; };` places every field at offset 0 and is as
  large as its largest field; otherwise it works like a `struct`. As a parameter (`int f(struct p x)`) the function
  gets a copy; as a return value (`struct p make(int x, int y)`) it gives a `struct`, also in `y = make(1, 2);`,
  `make(1, 2).x`, and `g(make(1, 2))`. Both work only for functions of the program (with a body, without `...`), not
  for pointers to functions.
- **`struct` in place and ahead:** a `struct` or `union` may be defined where its type stands: as a field
  (`union { int i; char b[4]; } u;`, `struct pos { char row, col; } at;`, also inside each other and as an array),
  global and local with variables behind it (`struct p { int x, y; } a, b = {1, 2};`, `struct { int n; } z;`), `static`
  in a function and in a `typedef`; an inner `struct` with a name is known afterwards as one of the top level (as in C).
  `struct node;` declares a `struct` ahead (`typedef struct node NODE;` and `struct node *p` of one not known yet too):
  pointers to it work at once (as a field, a parameter, a global, in a prototype); its fields, `sizeof`, a variable of
  it and arithmetic with the pointer only once its fields have come, as in C. A field without a name (C11's
  `union { ... };`) is not there.
- **Bit fields** of `int` and `unsigned` (also `typedef`s of them such as `DWORD`): `unsigned flags : 3, mode : 2;`,
  `int level : 5;` (with its sign), without a name (`unsigned : 4;` leaves bits free, `unsigned : 0;` starts a new
  `int`), in a `union` and in a `struct` in a `struct`, with `=`, `+=`, `|=`, `++` and so on as a statement and as a
  value in any expression; the debugger shows them. They lie as with gcc and Microsoft C: one bit field behind the
  other in an `int` from bit 0, one that does not fit any more in the next one. Where the two lay them out differently
  (a `char` or `short` right beside bit fields), cbelle reports an error. Not yet: an assignment to a bit field as a
  value (`x = s.f = 1`) and values in `{ }` for a `struct` with bit fields; `&` and `sizeof` of a bit field do not
  exist, as in C.
- **`void *`** works on every target as in C: it converts to and from any data pointer without a cast
  (`int *p = malloc(n * sizeof(int));`), as a variable, parameter, return value, field, array element, `typedef`
  (`typedef void *HANDLE;`) and with more stars (`void **`), and compares with any pointer and with 0. Dereferencing,
  indexing, `->` and pointer arithmetic need a cast first (gcc's byte arithmetic on `void *` is an extension and is
  rejected). Function pointers convert to `void *` and back without a cast, as gcc accepts them
  (`fp = GetProcAddress(m, "f");`); comparing the two needs a cast. `malloc` and the mem functions use `void *`; `qsort`
  in `stdlib.h` takes a comparison `int cmp(const void *, const void *)`. `tests/void_test.c` matches gcc.
- **Pointers to functions** (`int (*f)(int, int) = add;`, `typedef int (*op_fn)(int, int);`) work on every target
  as variables, parameters (callbacks such as `sum_map(a, n, twice)`), return values, `struct` fields, and arrays;
  globals also take initializers (`op_fn ops[] = {add, sub};`). Calls are `f(a, b)`, `(*f)(a, b)`, `ops[i](a, b)`,
  and `p->press(x)`. The name of a function (also `&add`) is its address and compares like a pointer (`f == add`,
  `f != 0`). Arguments and types are checked against the signature. Only functions of the program can be pointed
  to, and none with `...`; a function of the libc or a DLL is not supported (nor the `qsort` of msvcrt.dll with a
  comparison of the program; the `qsort` of `<stdlib.h>` is written in cBelle and takes one).
- **`long long`** is available on x86, x64, ARM64 and WebAssembly: `windows-x86`, `windows-x64`, `windows-arm64`,
  `linux-x86`, `linux-x64`, `linux-arm64`, `macos-x64`, `macos-arm64`, and `wasm32-wasi`. Types are `long long`,
  `unsigned long long` (also `long long int`), `long long *`, and `unsigned long long *`. A local takes two frame slots;
  a global supports 64-bit initializers. They also work as parameters, return values, `struct` fields, array elements,
  and pointer targets. All operators support them, as do conditions and arguments to DLL or libc calls, where each
  64-bit value passes in its own register (for example `printf("%lld")`). An 8-byte field sits on an 8-byte boundary
  inside its `struct`, and the `struct` size rounds up to a multiple of 8, matching Windows and Linux layouts such as
  `CONTEXT` (on `linux-x86` a 4-byte boundary, as gcc uses there). Integer literals outside 32 bits have type `long
  long`; in hex, values starting at `0x8000000000000000` have type `unsigned long long`. `LL` and `ULL` suffixes force
  64-bit types. A 64-bit literal works with `long long` and `unsigned long long`, just as a small literal works with
  `int` and `unsigned`. `(long long)i` sign-extends; `(unsigned long long)u` and pointer casts zero-extend; `(int)x`
  truncates to the low 32 bits. On x86 a value lives in the register pair `edx:eax`; `/` and `%` call a routine that
  cbelle emits after the functions; WebAssembly keeps the same pair in `$a` and the global `$hi`, with an `i64`
  instruction for each operation. On ARM32 (`windows-arm`, `linux-arm`) and the boards, `long long` is still an error.
  On x64, instructions add the `REX.W` prefix; on ARM64, they set the `sf` bit to pick `x` registers. Conditions
  normalize to 1 or 0 via `test rax, rax` or `cmp x0, #0`. `longlong_test.c` tests each operation against gcc.
- **`float` and `double`** are available on the same eight targets as `long long`: as locals, globals, parameters,
  return values, fields, array elements and pointer targets, with `+ - * /`, comparisons (with a NaN only `!=` is
  true), unary `-`, `!`, `++`/`--`, compound assignments, conditions and `?:`. Literals follow C: `1.5` is a `double`,
  `1.5f` a `float`, also `.5`, `1e10` and `0x1.8p3`, converted to the bits gcc gives; constants of globals and arrays
  are folded as gcc folds them (`double g = 1.0 / 3;`). Numbers mix as in C. Floating point converted implicitly to an
  integer drops the fraction and cbelle warns (a cast says it is meant); `double` to `float` is silent. Arithmetic runs
  in the FPU (SSE2 on x86 and x64, the FP registers on ARM64); a `double` is stored and passed like a `long long`, a
  `float` like an `unsigned`. DLL and libc calls pass and return `double` as each system's ABI wants it
  (`printf("%f")`, `sqrt`, `strtod`). `long double` is a `double` (as in Microsoft C; gcc gives it the 80 bits of
  the x87 on Linux x86 and x64), also `1.5L` and `%Lf`; `unsigned long double` is an error. A `double` field sits on
  an 8-byte boundary (4 on `linux-x86`). `%`, `&`, `|`, `^`, `~`, `<<`, `>>`, `switch` and an index reject floating
  point. ARM32 and the boards still report an error. `double_test.c`, `float_test.c`, `fp_calls_test.c`,
  `fp_layout_test.c` and `fp_libc_test.c` test it against gcc.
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
  `va_arg(ap, type)`, `va_end(ap)` and `va_copy(to, from)`. `va_arg` takes `int`, `unsigned`, pointers and, on x86, x64
  and ARM64, `long long` and `double` (a `float` behind `...` is passed as a `double`, as in C). A `va_list` (a
  `char *`, as gcc has it on x86) may be passed to another function. The arguments behind the `...` are evaluated first,
  from the last one; C leaves the order unspecified. `__stdcall` functions and functions at an address (`#pragma at`)
  cannot be variadic.
- **`printf` on every target:** `#include "printf.c"` after `console.c` adds `printf`, `sprintf`, `snprintf`,
  `vprintf`, `vsprintf` and `vsnprintf` from `lib/printf.c` (written in cBelle, output through `print`). It supports
  `%d %i %u %o %x %X %c %s %p %%`, the flags `-`, `+`, space, `#`, `0`, width and precision (also `*`), the length
  modifiers `hh h l j z t` and, on x86, x64, ARM64 and WebAssembly, `ll`; on x86, x64, ARM64 and WebAssembly also `%f %F
  %e %E %g %G %a %A` exactly as glibc, but only in a program with floating point (otherwise cbelle leaves that part out
  and `printf` stays small); not `%n`. `%p` prints `0x` and hex digits, `(nil)` for a null pointer, as glibc does.
- **Standard headers:** `#include <name>` is looked up in the `include` subfolder of each `-I` folder, so `-I lib` finds
  the headers of `lib/include`: `stdio.h` (the printf family, `getchar`, `putchar`, `puts`, `EOF`, and `FILE` with
  `fopen`, `fclose`, `fgetc`, `ungetc`, `fgets`, `fread`, `fputc`, `fputs`, `fwrite`, `fprintf`, `fseek`, `ftell`,
  `rewind`, `feof`, `ferror`, `remove`, `rename`, `stdin`, `stdout`, `stderr`: files on the PC and in the browser,
  `fopen` gives `NULL` on the boards; reads are buffered, writes go straight to the file, so nothing is lost when a
  program ends without `fclose`; no text mode, `"\n"` stays one byte on Windows too; `fdopen`, `fileno`, and
  `_snprintf`/`_vsnprintf` as the names of Windows), `stdlib.h` (`exit`, `abs`, `atoi`, `atol`, `strtol`, `strtoul` with
  bases 2 to 36 and `errno` `ERANGE`, `rand`, `srand`, `qsort`, `malloc`/`calloc`/`realloc`/`free` except on
  boards, and on x86, x64, ARM64 and WebAssembly `strtod`, `strtof` and `atof`, decimal and hex, correctly rounded as in
  glibc), `string.h` (the str and mem functions, the mem functions with `void *` as in C, `int` lengths; `strerror` with
  glibc's texts, `strcasecmp`, `strncasecmp`, `stricmp`, `strnicmp`, `strlwr`, `strupr`, and `strdup`/`strndup` except
  on boards), `errno.h` (`errno` and Linux's numbers, which Windows shares for these), `unistd.h` and `fcntl.h` (`open`
  with `O_RDONLY` ... `O_CREAT`, `O_TRUNC`, `O_APPEND`, `read`, `write`, `lseek`, `close`, `dup`, `unlink`, `getcwd`:
  descriptors over the handles of the console, 0 to 2 the standard ones; WebAssembly has no `dup`, the boards return
  -1), `time.h` (`time_t` is an `int`, seconds since 1970 in UTC up to 2038; `struct tm`, `time`, `gmtime`, `localtime`
  (the same as `gmtime`: no time zones), `mktime`, `clock` in milliseconds; `time` gives -1 on boards), `sys/timeb.h`
  (`struct timeb`/`_timeb`, `ftime`/`_ftime`), `setjmp.h` (`jmp_buf`, `setjmp`, `longjmp`, whose code cbelle generates
  itself on every target except WebAssembly: setjmp keeps the frame register of its caller, the stack pointer and the
  return address, longjmp takes them back from any depth of calls; `setjmp` may stand alone, as the value of a variable,
  or as the condition of `if`, `while` or `switch`, also with `!` or `== n`, the places C allows), `math.h` (x86, x64,
  ARM64 and WebAssembly: the C89 functions from the system's C library, msvcrt.dll, libm or libSystem; on WebAssembly,
  where WASI has none, from cBelle's `math_wasm.c`, with `sqrt`, `floor`, `ceil` and `fabs` as wasm instructions and
  `exp`, `log`, `pow`, `sin` ... written in C, within 2 units in the last place of glibc; `round`, `trunc`, `fmin`,
  `fmax`, `copysign` written in cBelle and identical everywhere; `hypot`, `isnan`, `isinf`, `isfinite`, `signbit`,
  `HUGE_VAL`, `INFINITY`, `NAN`, `M_PI` and the other POSIX constants), `signal.h` (on the PC: the system's `signal` and
  `raise`; a handler in the program works on Windows and `linux-x86` only for now, because elsewhere the libc passes the
  signal number in a register; `SIG_IGN` works everywhere), `ctype.h`, `stddef.h` (`size_t`, `NULL`, and `offsetof`, a
  constant through `__builtin_offsetof` as in gcc; `(size_t)&((T *)0)->field`, the form of older headers, is a constant
  too), `stdbool.h` and `limits.h`. The headers take the console as `con_print`, `con_millis`, `con_args` ...
  (`lib/<target>/console_core.c`), so a program with only `<stdio.h>` may define its own `print`, `millis` or `args`,
  as in C; `#include "console.c"` adds the short names as macros (`#define print con_print`, `lib/console_names.c`),
  and the map and the debugger show the `con_` names. A header, and every file it includes, is read only once; a
  repeated include is skipped, as include guards would do, and so is one of a file with `#pragma once`. Any other file
  of the program is read again by a second `#include`, as in C (X macros: one list in an `enum` and in an array of
  strings). An `#include` may stand inside `{ }`, but not in the body of a function (the map has one file per
  function).
- **Preprocessor lines** besides `#include`, `#define`, `#undef` and the conditionals: `#error text` stops with the
  text, `#warning text` reports it as a warning. An unknown `#pragma` is skipped with a warning (as gcc does with
  `-Wall`); `#pragma pack` is an error, since a `struct` would be laid out differently without it. An `#if` line may
  continue on the next with `\`, a comment may follow `#endif` and `#else`, and a form feed counts as white space.
- **Windows callbacks and subsystems (all four Windows targets):** functions called by Windows, such as window
  procedures, use `__stdcall`:
  `int __stdcall WndProc(unsigned hwnd, unsigned message, unsigned wparam, unsigned lparam) { ... }`. On x86 Windows,
  the caller pushes arguments right to left and the callee cleans up 16 bytes with `ret 16`. On x64, arguments arrive in
  rcx, rdx, r8, and r9, and the callee spills them into the caller's home space above the return address, restores rbx,
  and returns a sign-extended value in rax. On ARM64, arguments arrive in x0 .. x7, spill onto the stack ahead of the
  frame, and return sign-extended in x0. On ARM32, arguments arrive in r0 .. r3, spill below other saves via
  `push {r0-r3}`, restore r5, and pop the 16 bytes on return. Naming the function gives its address as a pointer to a
  `__stdcall` function (`LRESULT (__stdcall *)(HWND, ...)`, like `WNDPROC`; it also converts to `unsigned`, as it did
  before): `wc.lpfnWndProc = WndProc;`. The program does not call it, directly or through such a pointer; that goes
  through `CallWindowProcA`. `__stdcall` (`WINAPI`) on the declaration of a DLL function is accepted.
  `#pragma subsystem windows` builds a GUI subsystem EXE that starts without a console. `tests/callback.c` tests this.
  On x64 and ARM64, Windows structs contain 8-byte fields; the example defines `WNDCLASS` with explicit high-half words
  under `#ifdef _WIN64`.
- **`<windows.h>` (all four Windows targets)** provides a subset of the Windows header: types (`HWND`, `HINSTANCE`,
  `WPARAM`, `LPARAM`, `LRESULT`, `UINT`, `DWORD`, `BOOL`, `LPCSTR` ...), structs (`WNDCLASSA`, `WNDCLASSEXA`, `MSG`,
  `POINT`, `RECT`, `PAINTSTRUCT`, `CREATESTRUCTA`), constants (`WM_*`, `WS_*`, `BS_*`, `ES_*`, `MB_*`, `SW_*`,
  `CW_USEDEFAULT`, `IDC_ARROW` ...), the macros `LOWORD`, `HIWORD`, `RGB` and `MAKEINTRESOURCE`, and the ANSI functions
  of user32, gdi32 and kernel32, also under their generic names without the A (`MessageBox`, `LoadLibrary`), plus
  `GetProcAddress`, `VirtualAlloc`, `VirtualProtect` and `VirtualFree` with `PAGE_*` and `MEM_*`. A window program in
  the usual style (`LRESULT CALLBACK WndProc(...)`, `wc.lpfnWndProc = WndProc;`,
  `while (GetMessageA(&msg, NULL, 0, 0))`) compiles unchanged for every Windows target.
  `int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)` without `main` works as in C: cBelle supplies the `main` a C
  runtime would. On x64 and ARM64 a struct field marked `__ptr64` (`HWND __ptr64 hwnd;`, as the header does) takes 8
  bytes, matching the Windows layout of handles, pointers, `WPARAM` and `LPARAM`; stores clear the high half and loads
  read the low half (the program lives below 2 GB). `tests/windows_test.c` tests this. Not included: the W functions
  (`wchar_t`, `L"..."`) and the common controls.
- **Resources (all four Windows targets):** `#pragma resource icon "app.ico"` embeds the images of an icon file (shown
  by Explorer and the taskbar; `LoadIconA(instance, MAKEINTRESOURCE(1))` loads the first group, `#pragma resource icon
  5 "x.ico"` picks a number). `#pragma resource manifest` embeds a manifest selecting Common Controls 6 (modern
  controls) and `asInvoker`; `#pragma resource manifest "app.manifest"` embeds a file instead. File names are relative
  to the source file. The resources go into a fourth section `.rsrc` (headers of 0x400 bytes then); a DLL's manifest
  gets number 2. `tests/resource_test.c` tests this.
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
  makes `N * 3` evaluate to 7. Replacement lists can reference earlier value macros; a macro's own name inside its
  expansion is not expanded again, as in C (`#define snprintf _snprintf` with `#define _snprintf snprintf` yields
  `snprintf`). Adjacent string literals concatenate. The definition runs to end of line or `//`, skipping `/* */`
  comments on the line; a `\` at the end of a line continues it on the next. Repeating the exact same `#define` is
  allowed; changing the value for an existing name is an error, `#undef NAME` removes the name first. Value macros add
  no runtime overhead because token expansion happens in the lexer.
- **Function-like macros:** as in C: `#define MAX(a, b) ((a) > (b) ? (a) : (b))`. Arguments may contain commas inside
  parentheses or strings and may call macros themselves (`MAX(a, MAX(b, c))`); they are expanded before substitution
  unless they are next to `#` or `##`. `#x` stringizes an argument, `a ## b` pastes two pieces into one name or number,
  and `...` with `__VA_ARGS__` takes the remaining arguments. A macro name without a following `(` stays a plain name,
  and a macro does not expand itself inside its own replacement text. The argument count is checked; function-like
  macros are not available in `#if`.
- **`const` and `static`:** `const` is ignored in forms like `const char *p`, `char *const p`, and `(const char *)x`
  without write checking. `inline`, `register`, and `volatile` are ignored as well: they are hints to an optimizing
  compiler, and cbelle reads and writes every access as written (`volatile unsigned *reg` on board registers works).
  `static` on globals or functions is ignored because cBelle programs are single C files. `static` inside a function
  keeps its value between calls, as in C: `static int calls = 0;` is a global variable named like a local of its block,
  initialized once from a constant in the data. All global types work, including arrays with values, buffers and
  `struct`s; the address stays valid after `return`. The map lists it as a global, so the debugger shows the first of
  two equally named statics of different functions for both.
- **`typedef`** is allowed at top level and in a function: `typedef unsigned DWORD, *LPDWORD;`,
  `typedef unsigned char BYTE;`, `typedef char *LPSTR;`, `typedef struct node NODE;`,
  `typedef struct node { ... } NODE;`. An unnamed struct in `typedef struct { int x, y; } POINT;` receives the name
  `POINT`, including in the map. Typedef names work in declarations, parameters, return types, casts like `(DWORD)x`,
  and `sizeof(POINT)`. Chained typedefs (`typedef DWORD WORD32;`) and identical redefinitions are allowed. A typedef of
  an array (`typedef int jmp_buf[6];`) makes every declaration with it an array of that size (global, local, `static`,
  `extern`, a field; a parameter becomes a pointer to the first element, as in C; `jmp_buf *p` is a pointer to the whole
  array, `(*p)[i]` its element, `&env` its address); one size, elements `int`, `unsigned`, `char`, `short`, `long long`
  or a `struct`. A typedef in a function lasts to the end of its block and hides an outer one of the same name, as in C
  (a typedef with struct fields must stay at top level). Typedefs of functions are not supported; `LPSTR *p` is a
  pointer to a pointer. The map records the underlying type (such as `unsigned` rather than `DWORD`). `unsigned char`
  matches `char`, which is unsigned in cBelle.
- **`extern`:** `extern int counter;`, `extern char text[];`, `extern struct p g;` (also inside a function) declare a
  variable defined elsewhere in the program (a single C file), with the same type, so it may be used above its
  definition. `extern int f(int x);` is a prototype. A missing definition or one of a different type is an error.
- **Octal numbers** as in C: `0666`, `017u`.
- **`<stdint.h>`** provides `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `int32_t`, `uint32_t`, `intptr_t`, `uintptr_t`
  and their limits (`INT32_MAX` ...), plus `int64_t`/`uint64_t` on x86, x64, ARM64 and WebAssembly.
- **Predefined names:** `__func__` (the function's name as a `char *`), `__LINE__`, and `__FILE__` (the file name as
  given).
- **Global pointers** may start with the address of a global or an array: `int *gp = &g;`, `char *t = text;`,
  `struct p *q = &one;` (the program's start code stores them, as it does string addresses).
- **A `struct` defined inside a function** (`struct p { int x, y; };` as a statement of its own) is known from there
  on, like one of the top level.
- **Conditional compilation:** `#define NAME` (without value; the name then expands to nothing in the text, as in C),
  `#ifdef NAME`, `#ifndef NAME`, `#if` and `#elif` with a condition, `#else`, and `#endif`, including nested blocks.
  Conditions use C's integer operators, numbers, character constants, `defined(NAME)` and `defined NAME`; value macros
  expand in place, cBelle's predefined names are 1 and unknown names 0. Arithmetic is 32-bit `int` (C uses `intmax_t`),
  and `&&`, `||` and `?:` short-circuit. Skipped branches are not tokenized or parsed (so `#include` or `#pragma` inside
  them are skipped), though line numbers still increment. Each `#ifdef` must close with `#endif` in the same file.
  cBelle predefines `__CBELLE__`, standard system macros (`_WIN32`, `_WIN64`, `__linux__`, `__i386__`, `__x86_64__`,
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
  `sizeof(type)`, `sizeof x` (also `sizeof((tab)[0])` and `sizeof("text")`, its bytes with the 0), decimal and hex
  literals, `'c'`, and `"text"`. `*p` behaves like `p[0]` in both semantics and generated code. Dereferencing a
  `struct name *` with `*p` is an error (use `p->field`). Assignments and `++` / `--` are expressions as in C:
  `a = b = 0`, `if ((p = f()) != 0)`, `while ((c = s[i]) != 0)`, `p[n++] = c`, `*p++ = c`, `c = *p++`, `++x`; `x++`
  yields the old value. The place may be parenthesized (`(x) = 1`, `*(++(p->buf))`, as macros write it) or follow the
  value of a call (`strcpy(a, b)[n] = 0`, `head()->value = 5`). Unary `+x` and `(void)x` work. A value alone is a
  statement as in C (`x;`, `f() + 1;`, computed and dropped); without a call or an assignment in it cBelle warns, as gcc
  does. The comma operator works as in C: `while (c = next(), c != 0)`, `x = (a++, a * 2)`; the left side runs first and
  the value is the right one. In call arguments and array values the comma separates items. Escapes follow C:
  `\n \r \t \a \b \f \v \0 \\ \' \" \?`, octal with up to three digits (`\012`, at most `\377`), and `\x` with two hex
  digits. Adjacent string literals concatenate as in C (`"abc"` `"def"`), across lines and around comments. A trailing
  `\` at line end inside a string is rejected rather than joining lines as in C.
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
- **Omitted features:** preprocessor directives other than `#include`, `#define`, `#undef`, conditionals, `#error`,
  `#warning`, and `#pragma import`, `target`, `at`, `subsystem`, `dll`, `export`, `resource`, and `once`; typedefs of
  functions; `sizeof` on expressions like `sizeof(a + 1)`; floating point on ARM32 and the boards.
- **Local arrays and structs, `&x`:** a function can have `char buf[80]`, `int a[n]`, `long long a[n]`,
  `struct node s` and `struct node a[n]` (`n` a constant). The name of an array is the address of its first element,
  as in C; a local `struct` takes `.` and `&s`. A `struct` takes values in `{ }` (see below),
  and an array or a `struct` is not assigned as a whole.
- **Struct initializers:** as in C: `struct point p = {1, 2};`, `struct key keytab[] = {{"auto", 0}, {"break", 0}};`, at
  file scope, `static`, and local. Fields are initialized in order (a `union` its first member), the rest is zero; an
  array member takes `{ }` or a string. Inner braces of array elements may be omitted
  (`struct point a[] = {1, 2, 3, 4};`), and an open size comes from the values. File-scope values are constants, or a
  string or function name for a pointer member; local initializers take any expression and run each time the declaration
  is reached.
- **Arrays with values:** `int t[] = {1, 2, 3};` (the size from the values), `unsigned m[4] = {0xFF};` (the rest is 0),
  `char s[] = "abc";` (4 elements with the 0), `char s[3] = "abc";` (without the 0, as in C),
  `char d[] = {'a', 'b', 0};`, `long long v[] = {1, -2};`; a trailing comma is allowed. A global array takes constants;
  its values lie in the data of the file. A local array gets its values each time its declaration runs; `int`,
  `unsigned` and `long long` take any expressions (`int p[2] = {a, b + 1};`), `char` constants and strings. `&x` gives
  the address of a local, a parameter or a global variable (`swap(&a, &b)`); `&p` of a pointer is a pointer to a
  pointer. On Windows a frame larger than a page is touched page by page at the start of the function, as `__chkstk`
  does.
- **`int` with `unsigned`:** they mix as in C: the `int` becomes an `unsigned` (the same 32 bits), in an operation,
  an assignment, an argument, a `return` and `?:`. Where that changes the result, cbelle warns and translates the
  program anyway (exit code 0): at `<`, `<=`, `>`, `>=`, `/` and `%`, where `-1` counts as 4294967295
  (`file.c(12): warning: <: int with unsigned: compared as unsigned (...)`). A cast says which is meant:
  `(int)u < i`. `==`, `!=`, `+`, `-`, `*`, `&`, `|`, `^` give the same bits either way and stay silent.
- **`long long` with `int` and `unsigned`:** they mix as in C (the usual arithmetic conversions): an `int` is
  sign-extended, an `unsigned` zero-extended, and `long long` with `unsigned long long` gives `unsigned long long`, in
  every operator, comparison, assignment, argument, `return` and `?:`. A `long long` stored into 32 bits (assignment,
  argument, `return`) keeps its low half as in C, and cbelle warns (`warning: n: long long into int: the high 32 bits
  are lost`); a cast (`(int)x`) marks it as intended. As an array subscript and in `p + n` the low half counts
  (pointers have 32 bits). `mix64_test.c` matches gcc on every target with `long long`.
- **Stricter rules than C:**
  - `long` is `int` where C gives it 32 bits; on `linux-x64`, `linux-arm64`, and macOS (64 bits in C) it is an error;
    write `int` or `long long`.
  - A local variable cannot hide an `enum` constant or a `typedef` name (C allows both). It does hide a global
    variable, a function and a local of an outer block up to the end of its block, as in C.
  - Pointer arithmetic requires the pointer first and an `int` or `unsigned` operand (`p + n`, `p - n`, `p += n`,
    `p++`, `p - q` for matching pointer types). `n + p` is an error.
  - Both branches of `?:` must have matching types (`int` with `unsigned` gives `unsigned`). Literals fit `int` and
    `unsigned`, and `0` fits pointers. With `long long` they mix as above.
  - `switch` rejects `long long`.
  - A `struct` must be declared before use, though a field may point to its own `struct` type.
  - Decimal literals above 2147483647 are rejected (above 9223372036854775807 without `ULL` on x86, x64, ARM64 and
    WebAssembly).
  - Hex literals from `0x80000000` upward have type `unsigned` as in C, as do literals with `u` or `U` (`0xCCu`,
    `3000000000u`). On x86, x64, ARM64 and WebAssembly, values above 32 bits have type `unsigned long long`. `L` and
    `UL` work where `long` has 32 bits.
  - `\x` takes exactly two hex digits (C takes any number, so `\x41B` would be one character there).

## Known limitations

- `sizeof` has type `int` in cBelle rather than `unsigned` (`size_t`) as in C, so `-1 < sizeof x` is false in C and true
  in cBelle.
- A non-`void` function reaching its end without `return` is not diagnosed.
- A variable declaration as an unbraced `if` or `while` body (`if (x) int y = 1;`) is accepted, though invalid in C (it
  is an error with `do`).
- Missing symbols in `kernel32.dll` (or libc on Linux) for bodyless declarations only fail when loading the executable
  (only for called ones: unused declarations are not imported).
- Fixed limits apply: command line (16 arguments, 4096 characters), file paths (1024 characters), and diagnostic text
  (1024 characters).
- Constant expressions do not check for overflow; `INT_MIN / -1` triggers a division error during compilation.
