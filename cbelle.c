// The cBelle compiler, written in the C it translates: a small subset of C becomes a program, without an assembler
// and without a linker: a Windows program (x86 or Thumb on ARM with 32 bits, PE; x64 or ARM64, PE32+; for the
// console, or with windows: #pragma subsystem windows), a Linux program (x86 with 32 bits, x64, Thumb on ARM or
// ARM64, ELF, linked against the libc), a macOS program (x64 on Intel, Mach-O, linked against the libSystem) or a
// program for the console of a board (Thumb-1: Pico, Pico 2; Xtensa: ESP32, ESP32-S3; RISC-V: ESP32-C3,
// ESP32-S31):
//
//     cbelle <file.c> [<program>] [--map <file.map>] [-I <folder>] [--target <board>]
//
// Without the second name the program gets the name of the source with .exe (for a board, Linux and macOS without
// an extension; WebAssembly .wasm). --map writes the map for the debugger too (the lines, functions and variables; the format of
// asmonite_cc). -I: a folder #include looks in too. --target: windows-x86 (the default), windows-x64, windows-arm,
// windows-arm64, linux-x86, linux-x64, linux-arm, linux-arm64, macos-x64, macos-arm64, pico, pico2, esp32, esp32s3,
// esp32c3, esp32s31 or wasm32-wasi (WebAssembly, a .wasm for WASI); as #pragma target. --help (-h): the options and the targets. --version: the version.
//
// Exit codes: 0 = ok, 1 = a compile error, 2 = a usage or file error, 3 = no memory.
//
// The language. Every program of it is a program of C with the same meaning, if int has 32 bits and char is
// unsigned (gcc -funsigned-char):
//
//   types        int, unsigned, char *, int *, unsigned *, struct name *; void for a function without a value; each
//                pointer with more stars (char **argv, int **pp, struct node **link): &p of a pointer, *pp and pp[i]
//                are pointers; arrays of pointers (char *names[10]) at the top level, as locals and as fields, with
//                strings as values (char *w[] = {"a", "b"}); char *msg = "hi" at the top level: main stores the
//                addresses at its start (emit_pointer_values)
//   long long    the targets of 64 bits (windows-x64, windows-arm64, linux-x64, linux-arm64, macos-x64,
//                macos-arm64; an error elsewhere): long long,
//                unsigned long long, long long *, unsigned long long *: a local (two slots), a global (a first value of
//                64 bits), a parameter, a value, a field (on a multiple of 8, the struct rounded up to one, as Windows
//                and Linux lay it out), an array; whole in the register of an argument of a DLL (printf("%lld")). A
//                number that does not fit in 32 bits is a long long (hex from 0x8000000000000000 an unsigned long
//                long), LL and ULL behind it make it one; it goes with both. (long long)i widens with the sign,
//                (unsigned long long)u and a pointer with zeros, (int)x keeps the low half
//   short        short and unsigned short (also short int): 2 bytes, an element of an array (short a[10], also with
//                values) and behind a pointer (short *p), read as an int with its sign or with zeros, stored as its
//                low 16 bits; sizeof(short) 2. A short alone is a field of a struct or a variable (below)
//   char, short  variables alone (char c = 'a'; short s; unsigned short u;): a local, a global, static, a parameter, a
//                return value; an int when read, each store narrows it (char c = 300: 44), so do a parameter, return
//                and a cast ((char)x, (short)x, (unsigned short)x); in a word with zeros above (&c a char * to its
//                byte, &s a short *); without a value 0; sizeof(c) 1, sizeof(s) 2
//   long         an int (unsigned long an unsigned) where C gives it 32 bits: Windows, the targets of 32 bits, the
//                boards, wasm; an error on linux-x64, linux-arm64 and macOS, where C gives it 64 bits
//   top level    enum { A = 1, B };   int x = 5;   char *p;   int a[10];   unsigned u[4];   char text[80];
//                unsigned *sio = (unsigned *)0xD0000000; (an address with a cast: the registers of a board)
//                struct node { int value; struct node *next; int counts[3]; char name[8]; };  struct node g;
//                struct node nodes[10]; (a field is an int, an unsigned, a pointer, a char or a short alone, or an
//                array of int, unsigned, char, short or pointers, laid out as in C: each on a multiple of its size,
//                the struct rounded up to its largest field; struct { char a; short b; int c; } 8 bytes)
//                functions; several declarators behind one type, each with its own *: int a, b = 2, *p, c[4];
//   dimensions   int m[3][4], short cube[2][3][4], char names[3][8], struct p grid[2][3]: global, local, static; the
//                type is an array of all the elements (12 int), the sizes are at the variable (dim_list); m[i][j] the
//                element i * 4 + j, m[i] the address of its row (an int *); values {{1, 2}, {3}} or flat, a string a
//                row of chars, int m[][2] = {...}; a parameter int m[][4] is a pointer with the sizes (int a[] too);
//                sizeof m, m[0]; not a field of a struct; the map has all sizes (i32[3][4], map_sizes)
//   functions    int (*f)(int, int) = add; typedef int (*op_fn)(int, int); op_fn ops[] = {add, sub};: a pointer to a
//   as values    function of the program (TY_FUNC + its signature), a variable, parameter, value, field or element;
//                f(a, b), (*f)(a, b), ops[i](a, b), p->f(x) call it (the pointer under the arguments), &add, f == add
//   struct as    a = b; *p = *q; a[i] = x; struct p y = x;: a copy of its bytes from the address of the value
//   a value      (emit_struct_copy); union u { unsigned w; char b[4]; }: each field at 0, the size of the largest;
//                int f(struct p x): the caller passes the address, f copies it into its own block; struct p g():
//                the caller passes a block of its frame last (hidden_block), return x copies into it, g gives it
//   files     #include "file.c": its text in the place of the line, as in C; next to the file with the line, else
//                in a folder of -I; only at the top level, each file once (twice is an error: C would have its
//                definitions twice). #include <stdio.h>: a header of cBelle in the folder include of a folder of -I
//                (lib/include: stdio.h, stdlib.h, string.h, ctype.h ...); a header and the files it brings are read
//                once, again they are left out (as their guards do in C). <stdarg.h> is known without a file
//   functions    int f(int a, char *s) { ... }; a function is declared above its use: int f(int a, char *s);
//                A function that is declared and has no body in the file is a function of a DLL: of kernel32.dll
//                (stdcall), or of the one the last "#pragma import <file> [cdecl]" above it names (C ignores the
//                #pragma). cdecl: the caller takes the arguments off (msvcrt.dll); for a DLL only there "...": int
//                printf(char *format, ...); takes any int, unsigned or pointer behind the format. Only the functions
//                main reaches are in the program (called, &f, passed); each one is translated and checked.
//   main         int main(), void main(), int main(int argc, char **argv) (with console.c: argv[0] the name of the
//                program, then the words of args(); main calls con_main_args(&argc) at its start)
//   ...          a function of the program: int sum(int n, ...) reads the rest after #include <stdarg.h> (known
//                without a file) with va_list ap; va_start(ap, n); va_arg(ap, int); va_end(ap); va_copy(b, a).
//                va_arg takes int, unsigned, a pointer, long long; the arguments behind ... are computed first,
//                from the last one (C leaves the order open)
//   windows      a function that Windows calls (a window procedure; all four Windows targets): int __stdcall
//                WndProc(unsigned hwnd, unsigned message, unsigned wparam, unsigned lparam) { ... } takes its
//                arguments as Windows passes them (x86: on the stack, off itself with ret 16; x64: rcx, rdx, r8, r9
//                into the room above the return address, rbx back, the value with its sign in rax; ARM64: x0 .. x7
//                onto the stack in front of its frame, the value with its sign in x0; ARM: push {r0-r3} in front of
//                its frame, r5 back, the 16 bytes off at its end); its name alone
//                is its address, an unsigned (wc.lpfnWndProc = WndProc); the program does not call it. #pragma
//                subsystem windows: a program with windows, which Windows starts without a console.
//   dll          #pragma dll (or --dll; windows-x86, -x64, -arm, -arm64): a DLL instead of an exe (lib.dll), no main.
//                "#pragma export" above an int __stdcall function puts it into the export table (by its name,
//                sorted): other programs (cBelle with #pragma import, C, Delphi with stdcall, Python ctypes.WinDLL)
//                call it. Its entry (DllMain) puts in the addresses of the pointers of the top level and says 1; on
//                x86 and ARM32 the DLL has base relocations (Windows puts it anywhere, from 0x10000000 if that is
//                free). On x64 and ARM64 the code reaches everything from rip or pc, it wants 0x10000000 (ARM64:
//                0x180000000 with dynamic base, as Windows wants it, which puts it low) and may lie anywhere below 2 GB (the pointers have 32 bits): above, DllMain says 0 and the DLL does not load.
//                Pointers the caller passes must be below 2 GB too (a caller that is not "large address aware", as
//                an exe of cBelle).
//   linux        --target linux-x86, linux-x64, linux-arm, linux-arm64: an ELF the dynamic loader links against the
//                libc; a function without a body comes from libc.so.6 (another library: #pragma import libm.so.6),
//                each one cdecl, "..." with each one. On x64 and ARM64 int and pointers stay 32 bits: the program
//                at its fixed place, malloc below 2 GB; a function that gives a pointer into the libc or onto the
//                stack (getenv) does not fit.
//   macos        --target macos-x64: a Mach-O for macOS on Intel that dyld links against the libSystem
//                (/usr/lib/libSystem.B.dylib; another library: #pragma import /usr/lib/libz.dylib), each function
//                called as on Linux on x64. The program at its fixed place from 4 MB (no PIE, a small __PAGEZERO);
//                int and pointers 32 bits as on Linux: malloc, fopen and getenv give pointers above 4 GB and do
//                not fit (lib/macos/console.c needs none of them). --target macos-arm64: the same for Apple
//                Silicon, the code of ARM64; macOS keeps the lower 4 GB free there, so a pointer is an offset of
//                32 bits to the start of the program (x28 holds it), the heap is the zerofill segment __HEAP;
//                macOS starts it only signed: codesign -s - <program>.
//   boards       #pragma target pico (or another name of --target): the system the program is for. A board has
//                no DLLs: "#pragma at <address>" above the declaration of a function without a body puts it there
//                (the console of the Pico: #pragma at 0x20039E20 / void put_char(int c);).
//   switches     #define NAME, #ifdef NAME, #ifndef NAME, #if / #elif with a condition (defined, numbers, C's
//                operators), #else, #endif: a group the condition leaves out is not read. cbelle defines __CBELLE__, the names of gcc for the system (_WIN32, _WIN64, __linux__,
//                __i386__, __x86_64__, __aarch64__, __arm__, __xtensa__, __riscv) and CBELLE_ with the target in
//                capitals (CBELLE_WINDOWS_X86, CBELLE_LINUX_ARM, CBELLE_PICO2, CBELLE_ESP32S3)
//   #define      #define PORT 23457, #define NAME "asmodbg", #define MASK (A | B): from there on the name stands for
//                the tokens of its value, as in C; no parameters, no #undef, a second #define with another value is
//                an error
//   const        left out (C's const only forbids writing; cbelle does not check it), as inline, register and
//                volatile; static at the top level left out (the program is one file), in a function a global with
//                a local name: static int n = 0; keeps its value. 12u, 0xCCu: an unsigned. unsigned char is char
//                (char is unsigned). Escapes as in C: \n \t \0 \012 (octal) \x41 \a \b \f \v \\ \' \" \?
//   typedef      at the top level: typedef unsigned DWORD, *LPDWORD; typedef char *LPSTR; typedef struct node NODE;
//                typedef struct [name] { fields } POINT; (without a name the struct is called POINT): the name stands
//                for the type wherever a type may stand; no typedef of an array or a function, no pointer to a
//                pointer
//   statements   { }  if else  while  do while  for  switch case default  break  continue  return  x = e;
//                int x = e, *q;  x += e;  x++;  ++x;  p[i] = e;  p->value = e;  g.counts[2] += e;  *p = e;  (*p)++;
//                *p++ = e;  f(x);  goto end;  end: (a label);  arrays with values: int t[] = {1, 2};  char s[] = "abc";
//                a = 1, b = 2;  (the comma: each part a statement)
//   expressions  ?:  || && | ^ & == != < <= > >= << >> + - * / %   - ~ !   (int)x (unsigned)x (char *)x (int *)x
//                (unsigned *)x (struct name *)x   *p (the same as p[0]: not of a struct name *, which takes ->)
//                f(x)  p[i]  p->next->value  g.name  nodes[i].value  &g  &x  &nodes[i]  &p->value  &text[i]
//                sizeof(int) sizeof x sizeof *p  12  0x1F  'c'  "text" ("abc" "def" is one string, as in C: a long
//                text over lines); an assignment and ++ / -- also as a value: a = b = 0, if ((p = f()) != 0),
//                while ((c = s[i]) != 0), p[n++] = c, *p++ = c, c = *p++, ++x (as in C; an expression alone as a
//                statement only as an assignment or a call); the comma operator: while (c = next(), c != 0)
//   not there    the preprocessor (but #include "...", #define, the switches and #pragma import, target, at), macros
//                with parameters, floats, a struct as a value of a function without a body or with ...
//   warnings     int with unsigned in < <= > >= / %: the int becomes an unsigned, as in C (-1 a large number)
//   stricter     long long does not mix with int or unsigned without a cast; a local has no name of the top level
//                and none of another local that lives; p + n (not n + p); a struct is declared above its use (a
//                field may point to its own struct); \x with two hex digits only
//
// The parts of this file, in four groups, in the order a program goes through them (each part begins with a line
// "// ---------- name ----------", each group with "// ========== NAME =========="):
//
//   FRONT END
//     the system          what cbelle itself uses: the console, files, memory, the command line (kernel32.dll, on
//                         Linux the libc)
//     text helpers        small helpers for texts and numbers
//     output              messages, "file(line): message", the room of the tables
//     tokens and types    the tokens of the source; the types; then the structs of the program
//     command line        the arguments, the source file
//     lexer               the source becomes tokens; #include, #define, #ifdef, #pragma
//     symbols             the first pass: the top level into the table of the symbols
//   CODE GENERATION
//     code buffer         the machine code: bytes, labels, fixups; where code and data of each target go
//     what they share     the kinds of jumps, the conditions of a comparison, wide values
//     back end Thumb      Pico, Pico 2, Linux ARM, Windows on ARM (32 bits)
//     back end Xtensa     ESP32, ESP32-S3
//     back end RISC-V     ESP32-C3, ESP32-S31
//     back end A64        Windows on ARM64, Linux ARM64
//     back end x64        Windows x64, Linux x64
//     the operations      emit_*: what the parser asks for; each asks the target and calls its back end, x86 is
//                         written there
//     the map             the lines, variables and globals for the debugger, written with the code
//   PARSER (the second pass: it reads and calls the operations at once, no syntax tree)
//     expressions         an expression leaves its value in eax (r0, a2, a0, x0 on the others)
//     statements          if, while, do, for, switch, assignments, calls
//     functions           a function and its frame; the second pass
//   OUTPUT
//     the file            what every format shares; PE (Windows); ELF (Linux); the boards (Picos, ESP32, RISC-V)
//     writing, main       the file and the map written; main
//
// The constant families, all with a prefix: TK_ token kinds, SK_ symbol kinds, TY_ types, FX_ fixup kinds,
// JUMP_ the kinds of jumps, CC_ the conditions of a comparison, TARGET_ the systems.

// ========== FRONT END: from the source to the symbols ==========

// ---------- the system: what cbelle itself uses (the console, files, memory, the command line) ----------
// The functions of the system the compiler uses: the console, the files, the memory, the command line, the end. On
// Windows over kernel32.dll (gcc and clang take this part too, boot.c gives them its functions); cbelle for Linux
// and macOS (this file translated with a --target of Linux, macos-x64 or macos-arm64) has them over the libc. A file
// is a handle; INVALID_HANDLE: it could not be opened. path_slash: what goes between a folder of -I and a name.

#ifdef __CBELLE__
#ifdef __wasm__
#define OVER_WASI
#endif
#ifdef __linux__
#define OVER_LIBC
#endif
#ifdef __APPLE__
#define OVER_LIBC
#endif
#endif

unsigned INVALID_HANDLE = 0xFFFFFFFF;

#ifdef OVER_WASI
// WebAssembly (this file translated with --target wasm32-wasi): the functions of WASI. A file is a name in the folder
// WASI gives the program first (fd 3: the current folder of tests/wasm_run.mjs, the files of the page in the
// browser); the memory grows with memory.grow (wasm_memory_grow, an instruction of cbelle).
struct sys_iovec {
    char *base;
    int length;
};
int fd_write(int fd, struct sys_iovec *iovs, int count, char *done);
int fd_read(int fd, struct sys_iovec *iovs, int count, char *done);
int fd_close(int fd);
int path_open(int fd, int dirflags, char *path, int path_length, int oflags, int rights, int inheriting, int fdflags,
              char *opened);
int args_sizes_get(char *count, char *size);
int args_get(char *argv, char *buf);
void proc_exit(int code);
int wasm_memory_size();
int wasm_memory_grow(int pages);

int path_slash = '/';
char sys_word[8];
struct sys_iovec sys_iov;

int sys_count() {
    return sys_word[0] | (sys_word[1] << 8) | (sys_word[2] << 16) | (sys_word[3] << 24);
}

// n bytes at buf into the file h, all of them: 1 when they are written
int sys_write(unsigned h, char *buf, int n) {
    while (n > 0) {
        sys_iov.base = buf;
        sys_iov.length = n;
        if (fd_write((int)h, &sys_iov, 1, sys_word) != 0 || sys_count() <= 0) return 0;
        buf += sys_count();
        n -= sys_count();
    }
    return 1;
}

void sys_put_console(char *buf, int n) {
    sys_write(1, buf, n);
}

// the rights fd_read, fd_seek, fd_tell, fd_write, fd_filestat_get, fd_filestat_set_size (no more than the folder
// gives on); a new file: O_CREAT | O_TRUNC
unsigned sys_open(char *name, int writing) {
    if (name[0] == '.' && name[1] == '/') name += 2;
    int n = 0;
    while (name[n] != 0) n++;
    int oflags = 0;
    if (writing) oflags = 9;
    if (path_open(3, 1, name, n, oflags, 0x6000066, 0, 0, sys_word) != 0) return INVALID_HANDLE;
    return (unsigned)sys_count();
}

int sys_read(unsigned h, char *buf, int n) {
    sys_iov.base = buf;
    sys_iov.length = n;
    if (fd_read((int)h, &sys_iov, 1, sys_word) != 0) return -1;
    return sys_count();
}

void sys_close(unsigned h) {
    fd_close((int)h);
}

// The memory behind the data and the stack, handed out one block behind the other (16 bytes in front of each, its
// size in them); it comes with zeros from memory.grow and is never given back. A bigger block for the last one
// stays where it is; any other gets the bytes of the old one in a new one.
unsigned sys_place = 0, sys_end = 0;
char *sys_last = 0;

char *sys_memory(char *p, int n) {
    if (sys_place == 0) {
        sys_place = (unsigned)wasm_memory_size() * 65536;
        sys_end = sys_place;
    }
    unsigned size = (unsigned)(n + 16 + 15) / 16 * 16;
    char *q = (char *)sys_place;
    int keep = p != 0 && p == sys_last;
    if (keep) q = p - 16;
    while (sys_end < (unsigned)q + size) {
        if (wasm_memory_grow(16) < 0) return 0;
        sys_end += 0x100000;
    }
    int *head = (int *)q;
    head[0] = n;
    q += 16;
    if (p != 0 && !keep) {
        int *old_head = (int *)(p - 16);
        int old = old_head[0];
        for (int i = 0; i < old && i < n; i++) q[i] = p[i];
    }
    sys_last = q;
    sys_place = (unsigned)q + size - 16;
    return q;
}

// the arguments of WASI (each with a 0 behind it) as Windows gives its command line: each one in quotes, a blank
// between them
char sys_args[4096];
char sys_argv[1024];
char sys_line[12290];

char *sys_command_line() {
    int n = 0;
    if (args_sizes_get(sys_word, sys_word + 4) == 0) {
        int count = sys_count();
        n = sys_word[4] | (sys_word[5] << 8) | (sys_word[6] << 16) | (sys_word[7] << 24);
        if (count > 256 || n > 4095 || args_get(sys_argv, sys_args) != 0) n = 0;
    }
    int k = 0, first = 1;
    for (int i = 0; i < n; i++) {
        if (first) {
            if (k > 0) {
                sys_line[k] = ' ';
                k++;
            }
            sys_line[k] = '"';
            k++;
            first = 0;
        }
        if (sys_args[i] == 0) first = 1;
        sys_line[k] = sys_args[i] == 0 ? '"' : sys_args[i];
        k++;
    }
    sys_line[k] = 0;
    return sys_line;
}

void sys_exit(int code) {
    proc_exit(code);
}
#else
#ifndef OVER_LIBC
// a C++ compiler (g++, clang++) takes them by their names of C, as boot.c and kernel32.dll give them
#ifdef __cplusplus
extern "C" {
#endif
unsigned GetStdHandle(int n);
int WriteFile(unsigned h, char *buf, unsigned n, char *written, unsigned ov);
int ReadFile(unsigned h, char *buf, unsigned n, char *got, unsigned ov);
unsigned CreateFileA(char *name, unsigned access, unsigned share, unsigned sec, unsigned disp, unsigned flags,
                     unsigned tmpl);
int CloseHandle(unsigned h);
char *GetCommandLineA();
unsigned GetProcessHeap();
char *HeapAlloc(unsigned heap, unsigned flags, unsigned bytes);
char *HeapReAlloc(unsigned heap, unsigned flags, char *mem, unsigned bytes);
void ExitProcess(unsigned code);
#ifdef __cplusplus
}
#endif

enum {
    STD_OUTPUT_HANDLE = -11, GENERIC_WRITE = 0x40000000, FILE_SHARE_READ = 1, OPEN_EXISTING = 3,
    CREATE_ALWAYS = 2, FILE_ATTRIBUTE_NORMAL = 0x80, HEAP_ZERO_MEMORY = 8
};
unsigned GENERIC_READ = 0x80000000;
char sys_word[4];           // the number of bytes ReadFile and WriteFile have moved
int path_slash = '\\';

int sys_count() {
    return sys_word[0] | (sys_word[1] << 8) | (sys_word[2] << 16) | (sys_word[3] << 24);
}

// n bytes at buf onto the console
void sys_put_console(char *buf, int n) {
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), buf, (unsigned)n, sys_word, 0);
}

// the file name to read (writing 0), or to write anew (writing 1): its handle
unsigned sys_open(char *name, int writing) {
    if (writing) return CreateFileA(name, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    return CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
}

// up to n bytes of the file h into buf: how many (0 at its end), -1 when it cannot be read
int sys_read(unsigned h, char *buf, int n) {
    if (ReadFile(h, buf, (unsigned)n, sys_word, 0) == 0) return -1;
    return sys_count();
}

// n bytes at buf into the file h: 1 when all of them are written
int sys_write(unsigned h, char *buf, int n) {
    return WriteFile(h, buf, (unsigned)n, sys_word, 0) != 0 && sys_count() == n;
}

void sys_close(unsigned h) {
    CloseHandle(h);
}

// memory of n bytes for the bytes at p (0: new memory), the new bytes 0: its address; 0 when there is none
char *sys_memory(char *p, int n) {
    if (p == 0) return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (unsigned)n);
    return HeapReAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, p, (unsigned)n);
}

// the command line: the name of the program and the arguments, an argument with blanks in quotes
char *sys_command_line() {
    return GetCommandLineA();
}

// the end of the program, with this exit code
void sys_exit(int code) {
    ExitProcess((unsigned)code);
}
#else
// The libc of Linux and the libSystem of macOS (32 bits: an int, an unsigned and a pointer are alike, as size_t and
// off_t are). The numbers of the flags are those of x86 and ARM, of macOS where they differ.
#ifdef __cplusplus
extern "C" {
#endif
int write(int fd, char *buf, unsigned n);
int read(int fd, char *buf, unsigned n);
int open(const char *name, int flags, int mode);
int close(int fd);
char *mmap(char *address, unsigned length, int protection, int flags, int fd, int offset);
int munmap(char *address, unsigned length);
void _exit(int code);
#ifdef __APPLE__
int getpid();
int sysctl(int *name, unsigned count, char *old, char *old_size, char *new_value, int new_size);
#endif
#ifdef __cplusplus
}
#endif

enum { PROT_READ_WRITE = 3, MEMORY_HEAD = 16 };
// O_WRONLY | O_CREAT | O_TRUNC; MAP_PRIVATE | MAP_ANONYMOUS, on x64 with MAP_32BIT: the memory below 2 GB, where a
// pointer of 32 bits reaches it; macOS has no MAP_32BIT: MAP_FIXED at sys_place
#ifdef __APPLE__
enum { O_WRITE_NEW = 0x601, MAP_PRIVATE_ANONYMOUS = 0x1012 };
#else
enum { O_WRITE_NEW = 0x241 };
#ifdef __x86_64__
enum { MAP_PRIVATE_ANONYMOUS = 0x62 };
#else
enum { MAP_PRIVATE_ANONYMOUS = 0x22 };
#endif
#endif
int path_slash = '/';

void sys_put_console(char *buf, int n) {
    write(1, buf, (unsigned)n);
}

// A name without an extension (a program for Linux, the image of a board) is written with the right to run it (rwx
// for all, the umask of the user takes some away), any other name with rw.
unsigned sys_open(char *name, int writing) {
    int fd = -1;
    if (writing) {
        int dot = 0;
        for (int i = 0; name[i] != 0; i++) {
            if (name[i] == '.') dot = 1;
            else if (name[i] == '/') dot = 0;
        }
        fd = open(name, O_WRITE_NEW, dot ? 0x1B6 : 0x1FF);  // 0666 or 0777
    } else fd = open(name, 0, 0);
    if (fd < 0) return INVALID_HANDLE;
    return (unsigned)fd;
}

int sys_read(unsigned h, char *buf, int n) {
    return read((int)h, buf, (unsigned)n);
}

int sys_write(unsigned h, char *buf, int n) {
    return write((int)h, buf, (unsigned)n) == n;
}

void sys_close(unsigned h) {
    close((int)h);
}

// the place mmap is asked for: 0 (anywhere; on x64 MAP_32BIT keeps it below 2 GB); on ARM64 (no MAP_32BIT) a place
// below 2 GB above the heap of brk (the program from 0x400000, the heap at most about 1 GB behind it), behind the
// last block each time (Linux takes a place that is free as it is asked, else one above 4 GB); on macOS from 256 MB
// with MAP_FIXED (below 4 GB there is only the program, from 4 MB on; on Apple Silicon a pointer is an offset to the
// start of the program, and 256 MB from it is the segment __HEAP, which ends at sys_end). Each block on the start of
// a page (SYS_PAGE: 16 KB on Apple Silicon).
#ifdef __APPLE__
unsigned sys_place = 0x10000000;
#else
#ifdef __aarch64__
unsigned sys_place = 0x60000000;
#else
unsigned sys_place = 0;
#endif
#endif
#ifdef __arm64__
enum { SYS_PAGE = 16384 };
unsigned sys_end = 0x60000000;
#else
enum { SYS_PAGE = 4096 };
unsigned sys_end = 0;
#endif

// a block of mmap (it comes with zeros), its size in the MEMORY_HEAD bytes in front of it; a bigger one gets the
// bytes of the old one, which goes back
char *sys_memory(char *p, int n) {
    unsigned size = (unsigned)((n + MEMORY_HEAD + SYS_PAGE - 1) / SYS_PAGE * SYS_PAGE);
    if (sys_end != 0 && sys_place + size > sys_end) return 0;
    char *q = mmap((char *)sys_place, (unsigned)(n + MEMORY_HEAD), PROT_READ_WRITE, MAP_PRIVATE_ANONYMOUS, -1, 0);
    if ((int)q == -1) return 0;
    if (sys_place != 0) sys_place += size;
    int *head = (int *)q;
    head[0] = n;
    q += MEMORY_HEAD;
    if (p != 0) {
        int *old_head = (int *)(p - MEMORY_HEAD);
        int old = old_head[0];
        for (int i = 0; i < old && i < n; i++) q[i] = p[i];
        munmap(p - MEMORY_HEAD, (unsigned)(old + MEMORY_HEAD));
    }
    return q;
}

// /proc/self/cmdline (the arguments, each with a 0 behind it) as Windows gives its command line: each one in quotes,
// a blank between them. macOS: the arguments of sysctl KERN_PROCARGS2 (their number, the path of the program,
// zeros, then the arguments, each with a 0) in a buffer of the program (argv of main lies above 4 GB)
char sys_args[4096];
char sys_line[12290];
#ifdef __APPLE__
char sys_procargs[16384];
int sys_mib[3];
char sys_size[8];

// the 4 bytes at p as a number, the lowest first
int sys_u32(char *p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
}
#endif
char *sys_command_line() {
    int n = 0;
#ifdef __APPLE__
    sys_mib[0] = 1;                             // CTL_KERN
    sys_mib[1] = 49;                            // KERN_PROCARGS2
    sys_mib[2] = getpid();
    sys_size[1] = 0x40;                         // 16384 bytes
    if (sysctl(sys_mib, 3, sys_procargs, sys_size, (char *)0, 0) == 0) {
        int total = sys_u32(sys_size), count = sys_u32(sys_procargs), i = 4, seen = 0;
        while (i < total && sys_procargs[i] != 0) i++;
        while (i < total && sys_procargs[i] == 0) i++;
        while (i < total && seen < count && n < 4095) {
            sys_args[n] = sys_procargs[i];
            if (sys_procargs[i] == 0) seen++;
            n++;
            i++;
        }
    }
#else
    int fd = open("/proc/self/cmdline", 0, 0);
    if (fd >= 0) {
        int got = 1;
        while (got > 0 && n < 4095) {
            got = read(fd, sys_args + n, (unsigned)(4095 - n));
            if (got > 0) n += got;
        }
        close(fd);
    }
#endif
    int k = 0, first = 1;
    for (int i = 0; i < n; i++) {
        if (first) {
            if (k > 0) {
                sys_line[k] = ' ';
                k++;
            }
            sys_line[k] = '"';
            k++;
            first = 0;
        }
        if (sys_args[i] == 0) first = 1;
        sys_line[k] = sys_args[i] == 0 ? '"' : sys_args[i];
        k++;
    }
    sys_line[k] = 0;
    return sys_line;
}

void sys_exit(int code) {
    _exit(code);
}
#endif
#endif

// ---------- text helpers ----------

char digits[12];

int read_u32(char *p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
}

int str_eq(char *a, const char *b) {
    int i = 0;
    while (a[i] != 0 && a[i] == b[i]) i++;
    return a[i] == b[i];
}

int str_len(const char *s) {
    int n = 0;
    while (s[n] != 0) n++;
    return n;
}

void str_copy(char *dst, const char *s) {
    int i = 0;
    while (s[i] != 0) {
        dst[i] = s[i];
        i++;
    }
    dst[i] = 0;
}

// the n characters at a and at b are the same
int same_chars(const char *a, const char *b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}

// c is one of the characters of s
int char_in(int c, const char *s) {
    int i = 0;
    while (s[i] != 0) {
        if (s[i] == c) return 1;
        i++;
    }
    return 0;
}

int is_alpha(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

int is_digit(int c) {
    return c >= '0' && c <= '9';
}

int is_name_char(int c) {
    return is_alpha(c) || is_digit(c);
}

int is_hex(int c) {
    return is_digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

int hex_value(int c) {
    if (is_digit(c)) return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return c - 'A' + 10;
}

// the byte of the two hex digits at s
int hex_pair(const char *s) {
    return hex_value(s[0]) * 16 + hex_value(s[1]);
}

// the decimal digits of v (in digits, until the next call)
char *decimal_text(unsigned v) {
    char *p = digits + 11;
    *p = 0;
    while (1) {
        p--;
        *p = '0' + (int)(v % 10);
        v /= 10;
        if (v == 0) break;
    }
    return p;
}

// ---------- output: messages, errors, the room of the tables ----------
// The console (the output goes out in pieces), the two ends with a message, and the memory of the tables.

enum { OUT_PIECE = 65536, NAME_ROOM = 1024 };
char out_buffer[OUT_PIECE];
int out_length = 0;
char source_name[NAME_ROOM];

void flush() {
    sys_put_console(out_buffer, out_length);
    out_length = 0;
}

void out_char(int c) {
    if (out_length >= OUT_PIECE) flush();
    out_buffer[out_length] = c;
    out_length++;
}

void out(const char *s) {
    int i = 0;
    while (s[i] != 0) {
        out_char(s[i]);
        i++;
    }
}

// The files of the source: 0 the program, then the files #include brings. Their names are in file_text (name: the
// place of each), their bytes one behind the other in source (start .. end, 4 zero bytes behind each). A place in
// the source is the number of the file shl LINE_BITS + the line (toks[k].line, syms[s].line, the messages).
enum { LINE_BITS = 20, LINE_MASK = 0xFFFFF };
struct file {
    int name, start, end;
    int library;    // 1: a header of #include <...> or a file it brings (read once, again it is left out)
};
char *file_text = 0;
int file_text_length = 0;
struct file *files = 0;
int file_count = 0;
int file_last_line = 1;     // the place of the last line lex_file read (the end of file 0 when lex is done)
int lex_depth = 0;          // the { the lexer has read and not closed yet: an #include only stands at 0

// "file(line): " (line: a place, the file in its high bits)
void out_place(int line) {
    if (file_count > 0) out(file_text + files[line >> LINE_BITS].name);
    else out(source_name);
    out("(");
    out(decimal_text((unsigned)(line & LINE_MASK)));
    out("): ");
}

// "file(line): message", then the end with exit code 1
void fail(int line, const char *msg) {
    out_place(line);
    out(msg);
    out("\n");
    flush();
    sys_exit(1);
}

// "file(line): warning: message"; the translation goes on (main flushes the output at the end)
void warn(int line, const char *msg) {
    out_place(line);
    out("warning: ");
    out(msg);
    out("\n");
}

// "name: what" (not found, cannot be read, cannot be written), then the end with exit code 2
void file_error(const char *name, const char *what) {
    out(name);
    out(": ");
    out(what);
    out("\n");
    flush();
    sys_exit(2);
}

// The tables of the compiler grow: memory of n bytes for the bytes at p (0: new memory, all 0); its address.
// Without memory the compiler ends with exit code 3.
char *grow_bytes(char *p, int n) {
    p = sys_memory(p, n);
    if (p == 0) {
        out("cbelle: no memory\n");
        flush();
        sys_exit(3);
    }
    return p;
}

// Room for one more byte behind the n at p. A table needs no count of its room: the room becomes 2n + 1 each time n
// is 0 or a power of 2, so it is always more than n.
char *ensure_room_byte(char *p, int n) {
    if ((n & (n - 1)) != 0) return p;
    return grow_bytes(p, 2 * n + 1);
}

// the same for a table of ints
int *ensure_room_int(int *p, int n) {
    if ((n & (n - 1)) != 0) return p;
    return (int *)grow_bytes((char *)p, 4 * (2 * n + 1));
}

// the same for a table of records (a struct of size bytes each): syms = (struct sym *)ensure_room((char *)syms, n,
// sizeof(struct sym));
char *ensure_room(char *p, int n, int size) {
    if ((n & (n - 1)) != 0) return p;
    return grow_bytes(p, size * (2 * n + 1));
}

// ---------- tokens and types ----------
// The tokens are in toks: each its kind, line, value (a number), start and length (the text in the pool). The parser
// reads them from token on. A message is built in message (msg_...); the err_ functions end the compiler with it.

// TK_PRAGMA: "#pragma import <file> [cdecl]", its text the name of the file, its value 1 with cdecl; TK_EXPORT:
// "#pragma export" (the function below it goes into the export table of the DLL)
enum { TK_NAME = 0, TK_NUMBER = 1, TK_STRING = 2, TK_OP = 3, TK_EOF = 4, TK_PRAGMA = 5, TK_AT = 6, TK_EXPORT = 7 };
// TY_SPTR + n: a pointer to struct n; TY_SVAL + n: struct n itself (a global struct, an element a[i] of structs):
// only a field behind it (g.f, a[i].f) or & in front of it give a value. TY_I64, TY_U64: long long, unsigned long long
// (only on the targets with 64-bit registers); TY_PI64, TY_PU64 the pointers to them; TY_N64 a number of the source
// with 64 bits up to 0x7FFFFFFFFFFFFFFF, which goes with long long and unsigned long long (as TY_NUMBER with int and
// unsigned; a larger one is an unsigned long long). TY_TCHARP: the char * of a typedef, only as its type and as the
// base of a declaration (TY_PCHAR is char alone there); a declarator makes it TY_PCHAR. The parser asks about a type
// through is_pointer, is_struct_ptr, is_struct_val, has_struct, struct_of, pointed_to, not through these numbers.
// t + k * TY_DEEP: the pointer t (TY_PCHAR .. TY_PU64, TY_SPTR + n) with k stars more: char ** is TY_PCHAR + TY_DEEP,
// struct node ** TY_SPTR + n + TY_DEEP; its element is a pointer (4 bytes on every target). TY_I16, TY_U16: short,
// unsigned short, the base of a declaration (short *p, short a[10]) and the type of a variable alone; TY_PI16, TY_PU16
// the pointers to them (an element of 2 bytes, read as an int: with its sign, with zeros). TY_U8: a char variable
// alone. A variable of 1 or 2 bytes (small_size) lies in a word, its value with zeros above it: each store narrows it
// (& 0xFF, & 0xFFFF), a load of a short gives its sign; its value is an int (value_type), as C widens it.
// TY_FUNC + n: a pointer to a function of signature n (sig_ret, sig_count, sig_first; one number for each signature).
enum { TY_NONE = 0, TY_NUMBER = 1, TY_I32 = 2, TY_U32 = 3, TY_PCHAR = 4, TY_PINT = 5, TY_PU32 = 6, TY_I64 = 7,
       TY_U64 = 8, TY_PI64 = 9, TY_PU64 = 10, TY_N64 = 11, TY_TCHARP = 12, TY_I16 = 13, TY_U16 = 14, TY_PI16 = 15,
       TY_PU16 = 16, TY_U8 = 17, TY_SPTR = 1000, TY_SVAL = 2000, TY_FUNC = 3000, TY_DEEP = 65536 };
enum { MESSAGE_ROOM = 1024 };
char *source = 0;
int source_length = 0;
char *pool = 0;
int pool_length = 0;
// a number of 64 bits: value its low word, high its high word, wide 1 (long long) or 2 (unsigned long long); else
// high and wide are 0
struct tok {
    int kind, line, value, start, length;
    int high, wide;
};
struct tok *toks = 0;
int tok_count = 0, token = 0;
// a message, always with a 0 at its end
char message[MESSAGE_ROOM];
int message_length = 0;

// the text of token k: toks[k].length characters in the pool (no 0 at its end)
char *tok_text(int k) {
    return pool + toks[k].start;
}

// the text of token k is s (comparing a token with a C string)
int tok_is(int k, const char *s) {
    return same_chars(tok_text(k), s, toks[k].length) && s[toks[k].length] == 0;
}

// tokens a and b have the same text
int toks_same(int a, int b) {
    return toks[a].length == toks[b].length && same_chars(tok_text(a), tok_text(b), toks[a].length);
}

void msg_start() {
    message_length = 0;
    message[0] = 0;
}

void msg_char(int c) {
    if (message_length >= MESSAGE_ROOM - 1) return;
    message[message_length] = c;
    message_length++;
    message[message_length] = 0;
}

void msg_str(const char *s) {
    int i = 0;
    while (s[i] != 0) {
        msg_char(s[i]);
        i++;
    }
}

void msg_number(int v) {
    msg_str(decimal_text((unsigned)v));
}

// the text of token k; a number (it keeps its value, not its text) in decimal
void msg_token(int k) {
    if (toks[k].kind == TK_NUMBER && !toks[k].wide) msg_str(decimal_text((unsigned)toks[k].value));
    for (int i = 0; i < toks[k].length; i++) msg_char(pool[toks[k].start + i]);
}

// ---------- structs ----------
// The structs of the program: sdefs[n] (its name, its size, its fields in fdefs from first on), laid out as C does it:
// each field on a multiple of its alignment (a char 1, a short 2, an int, an unsigned, a pointer 4, a long long 8), the
// struct rounded up to its largest one (struct { char a; short b; int c; } 8 bytes, struct { char a, b, c; } 3). A
// field is an int, an unsigned, a pointer, a long long, a char or a short alone (type TY_I32, read as an int: access
// its access_size), or an array (count elements, type its pointer type as with an array of the top level).
struct sdef {
    int name;       // its token
    int words;      // the words it takes as a local or a global alone: its size rounded up
    int size;       // its bytes (sizeof), the step from one to the next in an array
    int align;      // the alignment of its largest field
    int first, fields;
    int is_union;   // a union: each field at 0, its size that of the largest
};
struct fdef {
    int name;       // its token
    int type;
    int offset;     // its place in words (a field on a multiple of 4: its place in bytes / 4)
    int bytes;      // its place in bytes
    int access;     // a char or a short alone: its access_size (1, 2, 3); else 0
    int count;      // an array: the number of its elements; else 0
};
struct sdef *sdefs = 0;
int struct_total = 0;
struct fdef *fdefs = 0;
int field_total = 0;

// the struct named by token k (declared above k), or -1
int find_struct(int k) {
    for (int i = 0; i < struct_total; i++) {
        if (sdefs[i].name <= k && toks_same(sdefs[i].name, k)) return i;
    }
    return -1;
}

// The names of typedef: typedef_name[i] its token, typedef_type[i] the type it stands for: a type of parse_base (int,
// unsigned, long long, unsigned long long, char, struct name: TY_SVAL + n) or a pointer (TY_PINT .. TY_PU64,
// TY_SPTR + n; char * is TY_TCHARP, since TY_PCHAR is char alone there)
int *typedef_name = 0, *typedef_type = 0;
int typedef_count = 0;

// struct or union at token k
int struct_word(int k) {
    return tok_is(k, "struct") || tok_is(k, "union");
}

// the typedef named by token k (declared above k), or -1
int find_typedef(int k) {
    if (typedef_count == 0 || toks[k].kind != TK_NAME) return -1;
    for (int i = 0; i < typedef_count; i++) {
        if (typedef_name[i] < k && toks_same(typedef_name[i], k)) return i;
    }
    return -1;
}

// The questions to a type go through these functions, not through the numbers: a pointer to a struct, a struct, the
// number n of its struct, what *p gives (pointed_to) and what &x gives (pointer_to)
int is_struct_ptr(int t) {
    return t >= TY_SPTR && t < TY_SVAL;
}

int is_struct_val(int t) {
    return t >= TY_SVAL && t < TY_FUNC;
}

// a struct or a pointer to one
int has_struct(int t) {
    return t >= TY_SPTR && t < TY_FUNC;
}

// a pointer to a function (int (*f)(int, int))
int is_func_ptr(int t) {
    return t >= TY_FUNC && t < TY_DEEP;
}

// The signatures of the pointers to functions: n has the type sig_ret[n] of its value and sig_count[n] parameters of
// the types sig_params[sig_first[n] ..]. The same signature has the same number (the same type, the same number).
int *sig_ret = 0, *sig_count = 0, *sig_first = 0, *sig_params = 0;
int sig_total = 0, sig_param_total = 0;

// the type TY_FUNC + n of the signature ret (n parameters ps); new behind the others
int func_type(int ret, int n, int *ps) {
    for (int i = 0; i < sig_total; i++) {
        if (sig_ret[i] != ret || sig_count[i] != n) continue;
        int same = 1;
        for (int j = 0; j < n; j++) {
            if (sig_params[sig_first[i] + j] != ps[j]) same = 0;
        }
        if (same) return TY_FUNC + i;
    }
    sig_ret = ensure_room_int(sig_ret, sig_total);
    sig_count = ensure_room_int(sig_count, sig_total);
    sig_first = ensure_room_int(sig_first, sig_total);
    sig_ret[sig_total] = ret;
    sig_count[sig_total] = n;
    sig_first[sig_total] = sig_param_total;
    for (int j = 0; j < n; j++) {
        sig_params = ensure_room_int(sig_params, sig_param_total);
        sig_params[sig_param_total] = ps[j];
        sig_param_total++;
    }
    sig_total++;
    return TY_FUNC + sig_total - 1;
}

int struct_of(int t) {
    if (t >= TY_SVAL) return t - TY_SVAL;
    return t - TY_SPTR;
}

int is_pointer(int t) {
    return t == TY_PCHAR || t == TY_PINT || t == TY_PU32 || t == TY_PI64 || t == TY_PU64 || t == TY_PI16 ||
           t == TY_PU16 || is_struct_ptr(t) || is_func_ptr(t) || t >= TY_DEEP;
}

// short *, unsigned short *: an element of 2 bytes
int short_pointer(int t) {
    return t == TY_PI16 || t == TY_PU16;
}

// short, unsigned short (the base of a declaration)
int short_base(int t) {
    return t == TY_I16 || t == TY_U16;
}

// a variable of 1 or 2 bytes (char c, short s, unsigned short u): as access_size 1 a char, 2 an unsigned short, 3 a
// short; else 0
int small_size(int t) {
    if (t == TY_U8) return 1;
    if (t == TY_U16) return 2;
    if (t == TY_I16) return 3;
    return 0;
}

// the type of the value of a variable of type t: an int for one of 1 or 2 bytes, else t
int value_type(int t) {
    if (small_size(t)) return TY_I32;
    return t;
}

// a pointer to struct n
int struct_ptr(int n) {
    return TY_SPTR + n;
}

// struct n itself
int struct_val(int n) {
    return TY_SVAL + n;
}

// a value of 64 bits: long long, unsigned long long, a number of 64 bits
int wide_type(int t) {
    return t == TY_I64 || t == TY_U64 || t == TY_N64;
}

const char *type_name(int t) {
    if (t == TY_I32 || t == TY_NUMBER) return "int";
    if (t == TY_U32) return "unsigned";
    if (t == TY_PCHAR) return "char *";
    if (t == TY_U8) return "char";
    if (t == TY_PINT) return "int *";
    if (t == TY_PU32) return "unsigned *";
    if (t == TY_I64 || t == TY_N64) return "long long";
    if (t == TY_U64) return "unsigned long long";
    if (t == TY_PI64) return "long long *";
    if (t == TY_PU64) return "unsigned long long *";
    if (t == TY_I16) return "short";
    if (t == TY_U16) return "unsigned short";
    if (t == TY_PI16) return "short *";
    if (t == TY_PU16) return "unsigned short *";
    return "void";
}

void msg_type(int t) {
    if (t >= TY_DEEP) {
        // char **: char * and a star
        msg_type(t - TY_DEEP);
        msg_str("*");
        return;
    }
    if (is_func_ptr(t)) {
        // int (*)(int, char *)
        int n = t - TY_FUNC;
        msg_type(sig_ret[n]);
        msg_str(" (*)(");
        for (int j = 0; j < sig_count[n]; j++) {
            if (j > 0) msg_str(", ");
            msg_type(sig_params[sig_first[n] + j]);
        }
        msg_str(")");
        return;
    }
    if (has_struct(t)) {
        if (sdefs[struct_of(t)].is_union) msg_str("union ");
        else msg_str("struct ");
        msg_token(sdefs[struct_of(t)].name);
        if (is_struct_ptr(t)) msg_str(" *");
        return;
    }
    msg_str(type_name(t));
}

// start a message with the text of token k (for check_assign: what is assigned)
void msg_token_start(int k) {
    msg_start();
    msg_token(k);
}

// an operator in a message: a compound one without its "=" (+= as +)
void msg_operator(int k) {
    int n = toks[k].length;
    if (n == 3 || (n == 2 && pool[toks[k].start + 1] == '=' && char_in(pool[toks[k].start], "+-*/%&|^"))) n--;
    for (int i = 0; i < n; i++) msg_char(pool[toks[k].start + i]);
}

void err_here(const char *msg) {
    fail(toks[token].line, msg);
}

// the message in message at the current token
void err_msg() {
    fail(toks[token].line, message);
}

// the error "<token k><msg>" in line
void fail_name(int line, int k, const char *msg) {
    msg_token_start(k);
    msg_str(msg);
    fail(line, message);
}

// the same at the current token
void err_name(int k, const char *msg) {
    fail_name(toks[token].line, k, msg);
}

// the error "<token k><a><type t><b>" at the current token
void err_type(int k, const char *a, int t, const char *b) {
    msg_token_start(k);
    msg_str(a);
    msg_type(t);
    msg_str(b);
    err_msg();
}

// the error "<operator k><a><type t><b>"
void err_optype(int k, const char *a, int t, const char *b) {
    msg_start();
    msg_operator(k);
    msg_str(a);
    msg_type(t);
    msg_str(b);
    err_msg();
}

// the error "<token k><a><token k><b>": "f is a function: f(...)"
void err_twice(int k, const char *a, const char *b) {
    msg_token_start(k);
    msg_str(a);
    msg_token(k);
    msg_str(b);
    err_msg();
}

// ---------- command line ----------

enum { ARG_ROOM = 4096, ARG_MAX = 16 };
char output_name[NAME_ROOM];
// "#pragma dll" (or --dll): the program is a DLL (the four Windows targets): no main; the functions with
// "#pragma export" above them are what other programs call (dll_line: the line of the #pragma, 0 for --dll)
int make_dll = 0, dll_line = 0;
char map_name[NAME_ROOM];
// the folders of -I: places in arg_text
int *include_dir = 0, include_dir_count = 0;
// the arguments of the command line, each with a 0 at its end
char *command_line = 0;
int command_pos = 0;
char arg_text[ARG_ROOM];
int arg_length = 0;
int arg_start[ARG_MAX];
int arg_count = 0;

// a word ends here: at the end of the line, in quotes at the next ", else at a space or tab
int ends_argument(int c, int quoted) {
    if (c == 0) return 1;
    if (quoted) return c == '"';
    return c == ' ' || c == '\t';
}

// the next word of the command line into arg_text, with a 0 at its end; 0 at the end of the line
int next_arg() {
    while (command_line[command_pos] == ' ' || command_line[command_pos] == '\t') command_pos++;
    if (command_line[command_pos] == 0) return 0;
    int quoted = command_line[command_pos] == '"';
    if (quoted) command_pos++;
    if (arg_count >= ARG_MAX) file_error("cbelle", "too many arguments");
    arg_start[arg_count] = arg_length;
    arg_count++;
    while (!ends_argument(command_line[command_pos], quoted)) {
        if (arg_length >= ARG_ROOM - 1) file_error("cbelle", "the command line is too long");
        arg_text[arg_length] = command_line[command_pos];
        arg_length++;
        command_pos++;
    }
    if (quoted && command_line[command_pos] == '"') command_pos++;
    arg_text[arg_length] = 0;
    arg_length++;
    return 1;
}

// the name s of a file into dst (NAME_ROOM bytes)
void copy_name(char *dst, char *s) {
    if (str_len(s) >= NAME_ROOM) file_error(s, "the name is too long");
    str_copy(dst, s);
}

// the name of the program: the one of the source with .exe instead of its extension (with_dot_exe 0: without one;
// main puts .wasm behind it for WebAssembly)
void set_output_name(int with_dot_exe) {
    int i = 0, dot = -1;
    while (source_name[i] != 0) {
        if (source_name[i] == '.') dot = i;
        else if (source_name[i] == '\\' || source_name[i] == '/' || source_name[i] == ':') dot = -1;
        i++;
    }
    if (dot < 0) dot = i;
    if (dot + 6 > NAME_ROOM) file_error(source_name, "the name is too long");
    for (int j = 0; j < dot; j++) output_name[j] = source_name[j];
    if (with_dot_exe && make_dll) str_copy(output_name + dot, ".dll");
    else if (with_dot_exe) str_copy(output_name + dot, ".exe");
    else output_name[dot] = 0;
}

// the systems cbelle makes programs for: Windows (x86, an exe), the Pico and the Pico 2 (Thumb-1, the bytes for the
// RAM of the programs of their console, from 0x20000000), the ESP32 and the ESP32-S3 (Xtensa, the same code: the
// bytes for their RAM at other places), the ESP32-C3 and the ESP32-S31 (RISC-V, RV32IM: the code as abelle_riscv
// makes it), Windows on ARM64 (A64, an exe of PE32+; the pointers stay 32 bits: the exe does not say it takes
// addresses above 2 GB, so Windows gives it its memory below them), Windows on x64 (the code of x86 with the changes
// of 64 bits, PE32+, the pointers 32 bits as on ARM64), Linux on x86 (the code of x86, an ELF that the dynamic loader
// links against libc.so.6), Linux on ARM (the Thumb code of the Picos, an ELF for armhf: every Raspberry Pi from the
// Pi Zero on), Linux on x64 and on ARM64 (the code of Windows on x64 and on ARM64 in an ELF of 64 bits, the pointers
// 32 bits: the program at its fixed place, malloc kept below 2 GB), Windows on ARM with 32 bits (the Thumb code of
// the Picos in a PE32 for ARMNT, its addresses moved by the loader: base relocations); a program for a board or for
// Linux has no extension
enum { TARGET_WINDOWS = 0, TARGET_PICO = 1, TARGET_PICO2 = 2, TARGET_ESP32 = 3, TARGET_ESP32S3 = 4, TARGET_ESP32C3 = 5,
       TARGET_ESP32S31 = 6, TARGET_ARM64 = 7, TARGET_X64 = 8, TARGET_LINUX_X86 = 9, TARGET_LINUX_ARM = 10,
       TARGET_LINUX_X64 = 11, TARGET_LINUX_ARM64 = 12, TARGET_WINDOWS_ARM = 13, TARGET_MACOS_X64 = 14,
       TARGET_MACOS_ARM64 = 15, TARGET_WASM = 16 };
int target = TARGET_WINDOWS;
int target_given = 0;       // --target named it
int target_named = 0;       // #pragma target named it (once in a program)
int target_asked = 0;       // an #ifdef asked whether a name is defined (the answer can depend on the target)

// the target named by the n characters at s ("windows-x86", "pico", "pico2"), -1 for another name
int target_number(char *s, int n) {
    if (n == 11 && same_chars(s, "windows-x86", 11)) return TARGET_WINDOWS;
    if (n == 4 && same_chars(s, "pico", 4)) return TARGET_PICO;
    if (n == 5 && same_chars(s, "pico2", 5)) return TARGET_PICO2;
    if (n == 5 && same_chars(s, "esp32", 5)) return TARGET_ESP32;
    if (n == 7 && same_chars(s, "esp32s3", 7)) return TARGET_ESP32S3;
    if (n == 7 && same_chars(s, "esp32c3", 7)) return TARGET_ESP32C3;
    if (n == 8 && same_chars(s, "esp32s31", 8)) return TARGET_ESP32S31;
    if (n == 13 && same_chars(s, "windows-arm64", 13)) return TARGET_ARM64;
    if (n == 11 && same_chars(s, "windows-x64", 11)) return TARGET_X64;
    if (n == 9 && same_chars(s, "linux-x86", 9)) return TARGET_LINUX_X86;
    if (n == 9 && same_chars(s, "linux-arm", 9)) return TARGET_LINUX_ARM;
    if (n == 9 && same_chars(s, "linux-x64", 9)) return TARGET_LINUX_X64;
    if (n == 11 && same_chars(s, "linux-arm64", 11)) return TARGET_LINUX_ARM64;
    if (n == 11 && same_chars(s, "windows-arm", 11)) return TARGET_WINDOWS_ARM;
    if (n == 9 && same_chars(s, "macos-x64", 9)) return TARGET_MACOS_X64;
    if (n == 11 && same_chars(s, "macos-arm64", 11)) return TARGET_MACOS_ARM64;
    if (n == 11 && same_chars(s, "wasm32-wasi", 11)) return TARGET_WASM;
    return -1;
}

// the code of ARM64 (A64; Windows, Linux and macOS)
int arm64() {
    return target == TARGET_ARM64 || target == TARGET_LINUX_ARM64 || target == TARGET_MACOS_ARM64;
}

// ARM64 with a pointer as an offset of 32 bits to the start of the program, which x28 holds: every access through a
// pointer is x28 + the offset (macOS on Apple Silicon keeps the lower 4 GB free; --based tries it on linux-arm64)
int based_given = 0;
int based() {
    return target == TARGET_MACOS_ARM64 || (based_given && target == TARGET_LINUX_ARM64);
}

// the code of x64 (Windows and Linux): that of x86 where the bytes are the same, 8 bytes for each value on the stack
int x64() {
    return target == TARGET_X64 || target == TARGET_LINUX_X64 || target == TARGET_MACOS_X64;
}

// a program for Linux: an ELF, its functions without a body from the libc (the name is not linux(): gcc defines that
// as a macro on Linux without -std=c99)
int elf() {
    return target == TARGET_LINUX_X86 || target == TARGET_LINUX_ARM || target == TARGET_LINUX_X64 ||
           target == TARGET_LINUX_ARM64;
}

// an ELF of 64 bits (Linux on x64 and on ARM64)
int elf64() {
    return target == TARGET_LINUX_X64 || target == TARGET_LINUX_ARM64;
}

// a program for macOS: the code of x64 (Intel) or of ARM64 (Apple Silicon) in a Mach-O, its functions without a
// body from the libSystem
int macos() {
    return target == TARGET_MACOS_X64 || target == TARGET_MACOS_ARM64;
}

// a system with a libc (Linux, macOS): the functions without a body from it, called as its ABI wants, exit at the end
int libc_os() {
    return elf() || macos();
}

// the stack the system gives lies above 4 GB (linux-x64, linux-arm64, macOS), where a local has no address of 32
// bits: the program takes its own, STACK_SIZE bytes in the image between the code and the data (the code below it
// does not take a write: a stack that runs over faults), and its start puts rsp or sp at its top
enum { STACK_SIZE = 0x800000 };
int stack_rva = 0;
int high_stack() {
    return (x64() || arm64()) && libc_os();
}

// a program for Windows (an exe)
int windows() {
    return target == TARGET_WINDOWS || target == TARGET_ARM64 || target == TARGET_X64 || target == TARGET_WINDOWS_ARM;
}

// Windows on ARM with 32 bits: Thumb in a PE32 (ARMNT)
int windows_arm() {
    return target == TARGET_WINDOWS_ARM;
}

// a program for Linux on ARM: the Thumb code of the Picos in an ELF
int elf_arm() {
    return target == TARGET_LINUX_ARM;
}

// a system on 32-bit ARM (Linux, Windows): the Thumb code, its libraries called as the Arm ABI wants it, every jump
// in a function a bl (a function may be longer than the 2 KB of a b)
int arm32_os() {
    return elf_arm() || target == TARGET_WINDOWS_ARM;
}

// WebAssembly (a module of wasm32 for WASI): the model of x86 with 32 bits, the value in a local, the stack in the
// linear memory; the functions without a body are imports of WASI
int wasm() {
    return target == TARGET_WASM;
}

// a board: no exe, no DLLs, the functions of its console at their addresses
int board() {
    return !windows() && !libc_os() && !wasm();
}

// the Pico or the Pico 2 (Thumb-1, the console in the RAM from PICO_RAM)
int pico() {
    return target == TARGET_PICO || target == TARGET_PICO2;
}

// the code of Thumb: the Picos, Linux and Windows on ARM
int thumb_code() {
    return pico() || arm32_os();
}

// the code of the ESP32 and the ESP32-S3 (Xtensa)
int xtensa() {
    return target == TARGET_ESP32 || target == TARGET_ESP32S3;
}

// the code of the ESP32-C3 and the ESP32-S31 (RISC-V)
int riscv() {
    return target == TARGET_ESP32C3 || target == TARGET_ESP32S31;
}

// the code of x86 and x64 (Windows and Linux on Intel)
int intel() {
    return !arm64() && !riscv() && !xtensa() && !thumb_code() && !wasm();
}

// a target with long long (its registers have 64 bits): x64 and ARM64
int wide_target() {
    return x64() || arm64();
}

// the name of target t, as --target and #pragma target take it (in the order of the TARGET_ constants)
const char *target_name(int t) {
    switch (t) {
    case TARGET_PICO: return "pico";
    case TARGET_PICO2: return "pico2";
    case TARGET_ESP32: return "esp32";
    case TARGET_ESP32S3: return "esp32s3";
    case TARGET_ESP32C3: return "esp32c3";
    case TARGET_ESP32S31: return "esp32s31";
    case TARGET_ARM64: return "windows-arm64";
    case TARGET_X64: return "windows-x64";
    case TARGET_LINUX_X86: return "linux-x86";
    case TARGET_LINUX_ARM: return "linux-arm";
    case TARGET_LINUX_X64: return "linux-x64";
    case TARGET_LINUX_ARM64: return "linux-arm64";
    case TARGET_WINDOWS_ARM: return "windows-arm";
    case TARGET_MACOS_X64: return "macos-x64";
    case TARGET_MACOS_ARM64: return "macos-arm64";
    case TARGET_WASM: return "wasm32-wasi";
    }
    return "windows-x86";
}

// the version of cBelle (its releases on GitHub: v1.0.0 ...)
#define CBELLE_VERSION "1.2.0"

// cbelle --version: the version; exit code 0
void version() {
    out("cBelle " CBELLE_VERSION "\n");
    flush();
    sys_exit(0);
}

// cbelle --help (-h, -?, /?): the call, the options, the targets, the exit codes; exit code 0
void help() {
    out("cBelle " CBELLE_VERSION ", Asmonite's C compiler: translates a subset of C straight into a program for\n"
        "Windows, Linux, macOS or a microcontroller board, with no assembler or linker needed.\n"
        "\n"
        "usage: cbelle <file.c> [<program>] [options]\n"
        "\n"
        "<program> is the file to write; without it, the name of the source with .exe (.dll for a DLL; no\n"
        "extension for Linux, macOS and the boards; .wasm for WebAssembly).\n"
        "\n"
        "options:\n"
        "  --target <target>   the system the program is for (the source can say it too: #pragma target pico)\n"
        "  --map <file.map>    also write the map for the Asmonite debugger (lines, functions, variables)\n"
        "  --dll               a DLL instead of an exe (the Windows targets; as #pragma dll): the functions\n"
        "                      with #pragma export above them (int __stdcall) are what other programs call\n"
        "  -I <folder>         an extra folder for #include \"...\", its folder include for <...> (more than once)\n"
        "  --help, -h          this help\n"
        "  --version           the version of cBelle\n"
        "\n"
        "targets:\n"
        "  windows-x86         Windows program, x86, 32 bits (PE); the default\n"
        "  windows-x64         Windows program, x64 (PE32+; int and pointers stay 32 bits)\n"
        "  windows-arm         Windows on ARM program, 32 bits, Thumb (PE32 for ARMNT)\n"
        "  windows-arm64       Windows on ARM program, ARM64 (PE32+; int and pointers stay 32 bits)\n"
        "  linux-x86           Linux program, x86, 32 bits (ELF, linked against libc.so.6)\n"
        "  linux-x64           Linux program, x64 (ELF; int and pointers stay 32 bits)\n"
        "  linux-arm           Linux program, ARM (armhf, Raspberry Pi), Thumb (ELF, linked against libc.so.6)\n"
        "  linux-arm64         Linux program, ARM64 (ELF; int and pointers stay 32 bits)\n"
        "  macos-x64           macOS program, Intel x64 (Mach-O; int and pointers stay 32 bits)\n"
        "  macos-arm64         macOS program, Apple Silicon (Mach-O; int and pointers stay 32 bits; sign it:\n"
        "                      codesign -s - <program>)\n"
        "  pico                Raspberry Pi Pico (RP2040), Thumb, runs from RAM under the board's console\n"
        "  pico2               Raspberry Pi Pico 2 (RP2350), Thumb, the same way\n"
        "  esp32               ESP32, Xtensa LX6: code in the IRAM, data in the DRAM\n"
        "  esp32s3             ESP32-S3, Xtensa LX7, the same way\n"
        "  esp32c3             ESP32-C3, RISC-V (RV32IM), from 0x40380000\n"
        "  esp32s31            ESP32-S31, RISC-V (RV32IM), from 0x2F000000\n"
        "  wasm32-wasi         WebAssembly module for WASI (node, wasmtime, a browser with a WASI layer)\n"
        "A Windows program runs in the console; with #pragma subsystem windows it is one with windows.\n"
        "A program for a board gets the functions of its console with #include \"console.c\" and\n"
        "-I lib/<target> -I lib (cBelle's lib folder).\n"
        "\n"
        "exit codes: 0 success, 1 error in the program, 2 wrong usage or a file that cannot be read or written,\n"
        "3 out of memory\n"
        "\n"
        "examples:\n"
        "  cbelle hello.c\n"
        "  cbelle hello.c --target windows-arm64\n"
        "  cbelle blink.c blink --target pico -I lib/pico -I lib --map blink.map\n");
    flush();
    sys_exit(0);
}

void get_args() {
    command_line = sys_command_line();
    next_arg();         // the name of the program: read and forgotten
    arg_count = 0;
    arg_length = 0;
    while (next_arg()) { }
    int n = arg_count;
    for (int i = 0; i < n; i++) {
        char *a = arg_text + arg_start[i];
        if (str_eq(a, "--help") || str_eq(a, "-h") || str_eq(a, "-?") || str_eq(a, "/?")) help();
        if (str_eq(a, "--version")) version();
    }
    // --map <file>: the map too; -I <folder>: #include looks there too (as many as wanted); --target <board>: the
    // system the program is for; all out of the list of the arguments
    int i = 0;
    while (i < n) {
        char *a = arg_text + arg_start[i];
        if ((str_eq(a, "--map") || str_eq(a, "-I") || str_eq(a, "--target")) && i + 1 < n) {
            char *value = arg_text + arg_start[i + 1];
            if (str_eq(a, "--map")) copy_name(map_name, value);
            else if (str_eq(a, "--target")) {
                target = target_number(value, str_len(value));
                if (target < 0) {
                    out("--target: windows-x86, windows-x64, windows-arm, windows-arm64, linux-x86, linux-x64,\n"
                        "linux-arm, linux-arm64, macos-x64, macos-arm64, pico, pico2, esp32, esp32s3, esp32c3,\n"
                        "esp32s31 or wasm32-wasi\n"
                        "(cbelle --help describes each one)\n");
                    flush();
                    sys_exit(2);
                }
                target_given = 1;
            } else {
                include_dir = ensure_room_int(include_dir, include_dir_count);
                include_dir[include_dir_count] = arg_start[i + 1];
                include_dir_count++;
            }
            for (int j = i; j < n - 2; j++) arg_start[j] = arg_start[j + 2];
            n -= 2;
        } else if (str_eq(a, "--dll")) {
            // a DLL, as #pragma dll says it
            make_dll = 1;
            for (int j = i; j < n - 1; j++) arg_start[j] = arg_start[j + 1];
            n--;
        } else if (str_eq(a, "--based")) {
            // linux-arm64 with the pointers of macOS on Apple Silicon (a test of the back end, not in --help)
            based_given = 1;
            for (int j = i; j < n - 1; j++) arg_start[j] = arg_start[j + 1];
            n--;
        } else i++;
    }
    if (n < 1 || n > 2) {
        out("usage: cbelle <file.c> [<program>] [--map <file.map>] [-I <folder>] [--target <board>]\n"
            "cbelle --help: the options and the targets\n");
        flush();
        sys_exit(2);
    }
    copy_name(source_name, arg_text + arg_start[0]);
    // without a name for the program: the one of the source, when the lexer knows the target (main)
    if (n == 2) copy_name(output_name, arg_text + arg_start[1]);
}

// the file name onto the end of source, with 4 zero bytes behind it (the lexer looks a few characters ahead); a new
// file of the source, its number; -1 if it cannot be opened
int read_into_source(char *name) {
    unsigned h = sys_open(name, 0);
    if (h == INVALID_HANDLE) return -1;
    int start = source_length;
    while (1) {
        source = grow_bytes(source, source_length + 65536 + 4);
        int n = sys_read(h, source + source_length, 65536);
        if (n < 0) file_error(name, "cannot be read");
        if (n == 0) break;
        source_length += n;
    }
    sys_close(h);
    for (int i = 0; i < 4; i++) source[source_length + i] = 0;
    // the name into file_text, with its 0
    int f = file_count;
    files = (struct file *)ensure_room((char *)files, f, sizeof(struct file));
    files[f].name = file_text_length;
    files[f].start = start;
    files[f].end = source_length;
    files[f].library = 0;
    file_count++;
    int i = 0;
    while (1) {
        file_text = ensure_room_byte(file_text, file_text_length);
        file_text[file_text_length] = name[i];
        file_text_length++;
        if (name[i] == 0) break;
        i++;
    }
    source_length += 4;
    return f;
}

// the file of the program: file 0
void read_source() {
    if (read_into_source(source_name) < 0) file_error(source_name, "not found");
}

// ---------- lexer and preprocessor (#include, #define, #ifdef, #pragma) ----------
// The source becomes the tokens; a place in the source is its line. Comments are // to the end of the line and
// /* to */.

void pool_add(int c) {
    pool = ensure_room_byte(pool, pool_length);
    pool[pool_length] = c;
    pool_length++;
}

void add_tok(int kind, int line, unsigned val, int pos, int n) {
    toks = (struct tok *)ensure_room((char *)toks, tok_count, sizeof(struct tok));
    toks[tok_count].kind = kind;
    toks[tok_count].line = line;
    toks[tok_count].value = (int)val;
    toks[tok_count].start = pos;
    toks[tok_count].length = n;
    toks[tok_count].high = 0;
    toks[tok_count].wide = 0;
    tok_count++;
}

// a token whose text is the bytes start..stop-1 of the source
void add_text_tok(int kind, int line, int start, int stop) {
    int p = pool_length;
    for (int i = start; i < stop; i++) pool_add(source[i]);
    add_tok(kind, line, 0, p, stop - start);
}

// the length of the operator at s (3, 2 or 1 characters); 0: there is none
int op_length(char *s) {
    int a = s[0], b = s[1];
    if ((a == '<' || a == '>') && b == a && s[2] == '=') return 3;
    if (a == '.' && b == '.' && s[2] == '.') return 3;
    if (b == '=' && char_in(a, "+-*/%&|^=!<>")) return 2;
    if (b == a && char_in(a, "<>&|+-")) return 2;
    if (a == '-' && b == '>') return 2;
    if (char_in(a, "+-*/%&|^~<>=()[]{},;!.:?")) return 1;
    return 0;
}

// the escape at source[i], the character behind a backslash: its value; escape_end the index behind it. As in C: \n
// \r \t \a \b \f \v \\ \' \" \?, an octal number of 1 to 3 digits (\012 is 10, \0 alone 0; at most \377), \x with
// two hex digits
int escape_end = 0;
int escape_value(int i, int line) {
    int c = source[i], v = 0;
    escape_end = i + 1;
    if (c >= '0' && c <= '7') {
        int n = 0;
        while (n < 3 && source[i + n] >= '0' && source[i + n] <= '7') {
            v = v * 8 + (source[i + n] - '0');
            n++;
        }
        if (v > 255) fail(line, "an octal escape is at most \\377 (one byte)");
        escape_end = i + n;
        return v;
    }
    switch (c) {
    case 'n': return 10;
    case 'r': return 13;
    case 't': return 9;
    case 'a': return 7;
    case 'b': return 8;
    case 'f': return 12;
    case 'v': return 11;
    case '\\': return 92;
    case '\'': return 39;
    case '"': return 34;
    case '?': return 63;
    case 'x':
        // exactly two hex digits; in C a third one would belong to the number too (\x41B is no character)
        if (!is_hex(source[i + 1]) || !is_hex(source[i + 2]) || is_hex(source[i + 3]))
            fail(line, "\\x needs two hex digits, not more");
        escape_end = i + 3;
        return hex_pair(source + i + 1);
    }
    msg_start();
    msg_str("unknown escape \\");
    msg_char(c);
    fail(line, message);
    return 0;
}

// one character of a string or of a char at source[i] onto the pool: itself, or the escape behind a backslash; the
// index behind it
int lex_char(int i, int line) {
    int c = source[i];
    if (c == 0 || c == '\n' || c == '\r') fail(line, "the string or the character has no end on this line");
    if (c != '\\') {
        pool_add(c);
        return i + 1;
    }
    i++;
    c = source[i];
    // C joins the two lines (the backslash and the line end go away): not in this language
    if (c == '\n' || c == '\r' || c == 0)
        fail(line, "a \\ at the end of a line in a string: a long text is \"abc\" \"def\" (the lines one string)");
    pool_add(escape_value(i, line));
    return escape_end;
}

// a number at source[i]; the index behind it. On a target with long long a number has up to 64 bits (cbelle itself
// has no long long: two words, v and high): one that does not fit in 32 bits is a long long (a decimal one, a hex one
// up to 0x7FFFFFFFFFFFFFFF) or an unsigned long long (hex from 0x8000000000000000 on), as in C; LL or ULL behind it
// makes it one. U alone behind it: an unsigned (0xCCu; up to 4294967295), on a target with long long an unsigned long
// long when it does not fit in 32 bits; its token has start 1 (a number has no text). L alone (also UL, LU) where long
// has 32 bits: the number as without it.
int lex_number(int i, int line) {
    unsigned v = 0, high = 0;
    int j = i, hex = 0, u = 0, ells = 0;
    // the suffix at the end of the name characters (u and l are no hex digits): U, L, LL in any order and case
    while (is_name_char(source[j])) j++;
    int end = j;
    while (end > i + 1 && (source[end - 1] == 'u' || source[end - 1] == 'U' || source[end - 1] == 'l' ||
                           source[end - 1] == 'L'))
        end--;
    int first_l = -1;
    for (int k = end; k < j; k++) {
        if (source[k] == 'u' || source[k] == 'U') u++;
        else {
            if (ells == 0) first_l = k;
            ells++;
        }
    }
    // (LL: two of the same, side by side)
    if (u > 1 || ells > 2 || (ells == 2 && source[first_l + 1] != source[first_l]))
        fail(line, "a number takes U, L, LL, UL or ULL behind it");
    j = i;
    if (source[i] == '0' && (source[i + 1] == 'x' || source[i + 1] == 'X')) {
        hex = 1;
        j = i + 2;
        while (is_hex(source[j])) {
            high = (high << 4) + (v >> 28);
            v = v * 16 + (unsigned)hex_value(source[j]);
            j++;
        }
        int n = j - i - 2;
        if (!wide_target() && (n == 0 || n > 8)) fail(line, "a hex number has 1 to 8 digits");
        if (n == 0 || n > 16) fail(line, "a hex number has 1 to 16 digits");
    } else {
        if (source[i] == '0' && is_digit(source[i + 1])) fail(line, "a number does not start with 0 (no octal)");
        while (is_digit(source[j])) {
            int d = source[j] - '0';
            if (!wide_target()) {
                // 214748364 is 0x7FFFFFFF / 10: up to it a digit still fits behind v (behind it, up to 7);
                // 429496729 is 0xFFFFFFFF / 10 (behind it, up to 5)
                if (u) {
                    if (v > 429496729 || (v == 429496729 && d > 5))
                        fail(line, "the number is too large for an unsigned");
                } else if (v > 214748364 || (v == 214748364 && d > 7)) fail(line, "the number is too large for an int");
                v = v * 10 + (unsigned)d;
            } else {
                // high:v times 10 plus d, in halves of 16 bits; 429496729 is 0xFFFFFFFF / 10
                unsigned a = (v & 0xFFFF) * 10 + (unsigned)d, b = (v >> 16) * 10 + (a >> 16);
                if (high > 429496729 || high * 10 > 0xFFFFFFFF - (b >> 16)) fail(line, "the number is too large");
                high = high * 10 + (b >> 16);
                v = (b << 16) + (a & 0xFFFF);
            }
            j++;
        }
    }
    if (j != end) fail(line, "a letter right behind a number");
    // LL, ULL: long long, unsigned long long; L, UL: long, an int or an unsigned where it has 32 bits
    int w = 0;
    if (ells == 2) {
        if (!wide_target())
            fail(line, "LL: long long is only on the targets of 64 bits (windows-x64, windows-arm64, linux-x64, "
                       "linux-arm64, macos-x64, macos-arm64)");
        w = 1;
        if (u) w = 2;
    }
    if (ells == 1 && (elf64() || macos()))
        fail(line, "L: long has 64 bits on Linux and macOS of 64 bits, cbelle has it only where it has 32 (LL: long "
                   "long)");
    j = end + u + ells;
    if (u && high != 0) w = 2;
    if (u && w == 0) {
        add_tok(TK_NUMBER, line, v, 1, 0);
        return j;
    }
    if (w == 0 && (high != 0 || (!hex && v > 0x7FFFFFFF))) w = 1;
    if (w == 1 && (high & 0x80000000) != 0) {
        if (!hex) fail(line, "the number is too large for a long long (ULL behind it: unsigned long long)");
        w = 2;
    }
    add_tok(TK_NUMBER, line, v, 0, 0);
    toks[tok_count - 1].high = (int)high;
    toks[tok_count - 1].wide = w;
    return j;
}

// the place behind the spaces and tabs at source[i]
int skip_blanks(int i) {
    while (source[i] == ' ' || source[i] == '\t') i++;
    return i;
}

// the word s stands at source[i] (not only the start of a longer name)
int source_word(int i, const char *s) {
    int n = str_len(s);
    return same_chars(source + i, s, n) && !is_name_char(source[i + n]);
}

// a name s and the text t are the same, the capital and small letters alike (the names of files on Windows)
int same_name(char *s, char *t) {
    int i = 0;
    while (1) {
        int a = s[i], b = t[i];
        if (a >= 'A' && a <= 'Z') a += 32;
        if (b >= 'A' && b <= 'Z') b += 32;
        if (a == '/') a = '\\';
        if (b == '/') b = '\\';
        if (a != b) return 0;
        if (a == 0) return 1;
        i++;
    }
    return 0;
}

char path_text[NAME_ROOM];

// the name of an #include (source[start..stop-1]) into path_text: try t -1 in the folder of file parent, else in
// the folder t of -I (header: in its folder include); a name with a drive or from the root as it is
void include_path(int t, int parent, int start, int stop, int header) {
    int n = 0;
    int absolute = (stop - start >= 2 && source[start + 1] == ':') || source[start] == '\\' || source[start] == '/';
    if (!absolute) {
        char *folder = file_text + files[parent].name;
        int end = 0;
        if (t < 0) {
            // the folder of the parent: its name up to its last \, / or :
            for (int k = 0; folder[k] != 0; k++) {
                if (folder[k] == '\\' || folder[k] == '/' || folder[k] == ':') end = k + 1;
            }
        } else {
            folder = arg_text + include_dir[t];
            end = str_len(folder);
        }
        for (int k = 0; k < end && n < NAME_ROOM - 2; k++) {
            path_text[n] = folder[k];
            n++;
        }
        if (t >= 0 && n > 0 && path_text[n - 1] != '\\' && path_text[n - 1] != '/') {
            path_text[n] = path_slash;
            n++;
        }
        if (header && n > 0 && n < NAME_ROOM - 10) {
            // the folder include, then the slash the folder ends with (-I lib/ in check.sh: a /)
            int slash = path_text[n - 1];
            const char *sub = "include";
            for (int k = 0; k < 7; k++) {
                path_text[n] = sub[k];
                n++;
            }
            path_text[n] = slash;
            n++;
        }
    }
    for (int k = start; k < stop && n < NAME_ROOM - 1; k++) {
        path_text[n] = source[k];
        n++;
    }
    path_text[n] = 0;
    // on Linux and macOS a \ is a / (-I lib\pico as on Windows; there a / works too)
    if (path_slash == '/') {
        for (int k = 0; k < n; k++) {
            if (path_text[k] == '\\') path_text[k] = '/';
        }
    }
}

void lex_file(int f);

// 1 after #include <stdarg.h>: va_list is a type (char *), va_start, va_arg, va_end and va_copy are known
int stdarg = 0;

// #include "name" or <name> (source[i] at the quote or the <). "name": the file next to the file of the line, else in
// a folder of -I. <name>: a header of cBelle in the folder include of a folder of -I (lib/include); <stdarg.h> is
// known without a file (as in every compiler: the arguments of ... are its own business). The file is lexed here, its
// tokens in the place of the line, as C does. A file of the program that is there already is an error: C would get
// its definitions twice. A header and the files it brings are read once; again they are left out, as the guards of a
// header do in C. The index behind the line.
int lex_include(int i, int line) {
    // (inside a function its lines would be of two files: the map has one file for each function)
    if (lex_depth > 0) fail(line, "#include stands at the top level, not inside { }");
    int header = source[i] == '<';
    if (!header && source[i] != '"')
        fail(line, "#include: the name in quotes (#include \"file\") or in <> (#include <stdio.h>)");
    int start = i + 1;
    i = start;
    while ((header && source[i] != '>') || (!header && source[i] != '"')) {
        if (source[i] == 0 || source[i] == '\n' || source[i] == '\r')
            fail(line, "#include: the name has no end");
        i++;
    }
    int stop = i;
    i = skip_blanks(i + 1);
    if (source[i] != 0 && source[i] != '\n' && source[i] != '\r' && !(source[i] == '/' && source[i + 1] == '/'))
        fail(line, "#include: nothing else on the line");
    if (stop - start + 1 >= NAME_ROOM - 10) fail(line, "#include: the name is too long");
    if (header && stop - start == 8 && same_chars(source + start, "stdarg.h", 8)) {
        stdarg = 1;
        return i;
    }
    int parent = line >> LINE_BITS;
    int f = -1;
    for (int t = -1 + header; f < 0 && t < include_dir_count; t++) {
        include_path(t, parent, start, stop, header);
        for (int k = 0; k < file_count; k++) {
            if (same_name(path_text, file_text + files[k].name)) {
                if (header || files[parent].library || files[k].library) return i;
                msg_start();
                for (int m = start; m < stop; m++) msg_char(source[m]);
                msg_str(" is included twice (C would have its definitions twice)");
                fail(line, message);
            }
        }
        f = read_into_source(path_text);
    }
    if (f < 0) {
        msg_start();
        msg_str("#include: ");
        if (header) msg_char('<');
        for (int k = start; k < stop; k++) msg_char(source[k]);
        if (header) msg_str("> not found (the headers of cBelle are in lib/include: -I lib)");
        else msg_str(" not found");
        fail(line, message);
    }
    files[f].library = header || files[parent].library;
    lex_file(f);
    return i;
}

// the rest of the line of a # from i on is blank, or a comment // (as in C): the index of its end (the lexer reads
// the comment); else the message msg
int directive_end(int i, int line, const char *msg) {
    i = skip_blanks(i);
    if (source[i] == '/' && source[i + 1] == '/') return i;
    if (source[i] != 0 && source[i] != '\n' && source[i] != '\r') fail(line, msg);
    return i;
}

// "#pragma target <board>": the system the program is for (windows-x86, pico, pico2), once in the program; with
// --target the same. The index behind the line.
int lex_target(int i, int line) {
    int start = i;
    while (is_name_char(source[i]) || source[i] == '-') i++;
    int t = target_number(source + start, i - start);
    if (t < 0) {
        fail(line, "#pragma target windows-x86, windows-x64, windows-arm, windows-arm64, linux-x86, linux-x64, "
                   "linux-arm, linux-arm64, macos-x64, macos-arm64, pico, pico2, esp32, esp32s3, esp32c3, "
                   "esp32s31 or wasm32-wasi");
    }
    if (target_named) fail(line, "#pragma target stands once in the program");
    if (target_asked && !target_given)
        fail(line, "#pragma target stands above the first #ifdef (the names it defines depend on the target)");
    if (target_given && t != target) {
        msg_start();
        msg_str("the program is for ");
        msg_str(target_name(t));
        msg_str(": --target says ");
        msg_str(target_name(target));
        fail(line, message);
    }
    target = t;
    target_named = 1;
    return directive_end(i, line, "more text behind the #pragma");
}

// "#pragma subsystem windows" (or console): the exe is a program with windows (Windows starts it without a console)
// or one for the console (the default). The index behind the line.
int gui = 0, gui_line = 0;

int lex_subsystem(int i, int line) {
    if (source_word(i, "windows")) gui = 1;
    else if (source_word(i, "console")) gui = 0;
    else fail(line, "#pragma subsystem windows (a program with windows) or console");
    gui_line = line;
    while (is_name_char(source[i])) i++;
    return directive_end(i, line, "more text behind the #pragma");
}

// "#pragma at <address>": a token TK_AT, its value the address; the function declared right below it is one of the
// board at that address (the console of the Pico: put_char at 0x20039E20). The index behind the line.
int lex_at(int i, int line) {
    if (lex_depth > 0) fail(line, "#pragma at stands at the top level, not in a function");
    if (!is_digit(source[i])) fail(line, "#pragma at needs an address: #pragma at 0x20039E20");
    i = lex_number(i, line);
    toks[tok_count - 1].kind = TK_AT;
    return directive_end(i, line, "more text behind the #pragma");
}

// The switches: "#define NAME" (a name for #ifdef), "#ifdef NAME", "#ifndef NAME", "#else", "#endif"; and
// "#define NAME value": the name stands for the tokens of the value from there on (as in C; no parameters). A group
// the condition leaves out is not read, only its comments, strings and lines with # (an #ifdef in it, its #else and
// #endif); its lines count. An #ifdef has its #endif in its own file. The names of the program (their text in the
// source) are in define_start and define_length, their values in define_value .. define_value_end (start -1: none),
// the open #ifdef in conds; cond_skip: the depth of the #ifdef whose group is left out (0: none), cond_base: the open
// #ifdef of the files around the one the lexer reads; define_values: the number of names with a value, define_depth:
// the values being read inside each other.
enum { COND_ROOM = 32, DEFINE_DEPTH = 16 };
struct cond {
    int line, negated, has_else;
    int taken;          // a group of it was read (#if, #elif: one at most; #else only without one)
};
struct cond conds[COND_ROOM];
int cond_count = 0, cond_skip = 0, cond_base = 0;
int *define_start = 0, *define_length = 0, *define_value = 0, *define_value_end = 0;
int define_count = 0, define_values = 0, define_depth = 0;

// the n characters at s are the text w
int name_is(char *s, int n, const char *w) {
    return n == str_len(w) && same_chars(s, w, n);
}

// The names cbelle defines for the target: __CBELLE__, the names of gcc and clang for the system (_WIN32, _WIN64,
// __linux__, __i386__, __x86_64__, __aarch64__, __arm__, __xtensa__, __riscv) and CBELLE_ with the name of the target
// in capitals, a - as _ (CBELLE_WINDOWS_X86, CBELLE_LINUX_ARM, CBELLE_PICO2, CBELLE_ESP32S3)
int predefined(char *s, int n) {
    if (name_is(s, n, "__CBELLE__")) return 1;
    if (name_is(s, n, "_WIN32")) return windows();
    if (name_is(s, n, "_WIN64")) return windows() && (x64() || arm64());
    if (name_is(s, n, "__linux__")) return elf();
    if (name_is(s, n, "__APPLE__") || name_is(s, n, "__MACH__")) return macos();
    if (name_is(s, n, "__i386__")) return target == TARGET_WINDOWS || target == TARGET_LINUX_X86;
    if (name_is(s, n, "__x86_64__")) return x64();
    if (name_is(s, n, "__aarch64__")) return arm64();
    if (name_is(s, n, "__arm64__")) return target == TARGET_MACOS_ARM64;
    if (name_is(s, n, "__arm__")) return target == TARGET_PICO || target == TARGET_PICO2 || arm32_os();
    if (name_is(s, n, "__xtensa__")) return xtensa();
    if (name_is(s, n, "__riscv")) return riscv();
    if (name_is(s, n, "__wasm__") || name_is(s, n, "__wasm32__") || name_is(s, n, "__wasi__")) return wasm();
    const char *t = target_name(target);
    if (n != 7 + str_len(t) || !same_chars(s, "CBELLE_", 7)) return 0;
    for (int k = 0; t[k] != 0; k++) {
        int c = t[k];
        if (c >= 'a' && c <= 'z') c -= 32;
        else if (c == '-') c = '_';
        if (s[7 + k] != c) return 0;
    }
    return 1;
}

// the #define of the name source[start .. start + n - 1] above: its index, -1 if there is none
int find_define(int start, int n) {
    for (int k = 0; k < define_count; k++) {
        if (define_length[k] == n && same_chars(source + define_start[k], source + start, n)) return k;
    }
    return -1;
}

// the name source[start .. start + n - 1] is defined: by cbelle or by a #define above
int is_defined(int start, int n) {
    return predefined(source + start, n) || find_define(start, n) >= 0;
}

// the end of the name behind #define, #ifdef or #ifndef at source[i]; else the message msg
int directive_name(int i, int line, const char *msg) {
    if (!is_alpha(source[i])) fail(line, msg);
    while (is_name_char(source[i])) i++;
    return i;
}

// "#define NAME" or "#define NAME value" (source[i] at the name): it is defined from here on. The value goes up to
// the end of the line or a comment // (a /* */ inside the line is skipped; one that goes on below ends it). The same
// #define twice is allowed, as in C; another value for a name is an error (there is no #undef), and so is a value
// for a name of cbelle. The index behind the value.
int lex_define(int i, int line) {
    int stop = directive_name(i, line, "#define needs a name: #define FAST");
    if (source[stop] == '(') fail(line, "#define with parameters: there are no macros (a function instead)");
    int value = skip_blanks(stop), end = value, last = value;
    while (source[end] != 0 && source[end] != '\n' && source[end] != '\r') {
        int c = source[end];
        if (c == '/' && source[end + 1] == '/') break;
        if (c == '/' && source[end + 1] == '*') {
            int k = end + 2;
            while (source[k] != 0 && source[k] != '\n' && source[k] != '\r'
                   && !(source[k] == '*' && source[k + 1] == '/'))
                k++;
            if (source[k] != '*') break;
            end = k + 2;
        } else if (c == ' ' || c == '\t') end++;
        else {
            end++;
            if (c == '"' || c == '\'') {
                while (source[end] != c) {
                    if (source[end] == 0 || source[end] == '\n' || source[end] == '\r')
                        fail(line, "a string or a character in the value of #define has no end on its line");
                    if (source[end] == '\\' && source[end + 1] != '\n' && source[end + 1] != '\r') end++;
                    end++;
                }
                end++;
            }
            last = end;
        }
    }
    if (value == stop && last > value) fail(line, "#define NAME value: a blank between the name and the value");
    if (predefined(source + i, stop - i)) {
        if (last > value) fail(line, "cbelle defines this name itself, without a value");
        return end;
    }
    int d = find_define(i, stop - i);
    if (d >= 0) {
        int n = define_value[d] < 0 ? 0 : define_value_end[d] - define_value[d];
        if (n != last - value || (n > 0 && !same_chars(source + define_value[d], source + value, n)))
            fail(line, "a second #define of the name with another value (there is no #undef)");
        return end;
    }
    define_start = ensure_room_int(define_start, define_count);
    define_length = ensure_room_int(define_length, define_count);
    define_value = ensure_room_int(define_value, define_count);
    define_value_end = ensure_room_int(define_value_end, define_count);
    define_start[define_count] = i;
    define_length[define_count] = stop - i;
    define_value[define_count] = -1;
    if (last > value) {
        define_value[define_count] = value;
        define_value_end[define_count] = last;
        define_values++;
    }
    define_count++;
    return end;
}

// "#ifdef NAME" (negated 0) or "#ifndef NAME" (negated 1), source[i] at the name: its group is read when the name is
// defined (#ifndef: when it is not). In a group that is left out the one inside is left out too. The index behind
// the line.
int lex_ifdef(int i, int line, int negated) {
    int stop = negated ? directive_name(i, line, "#ifndef needs a name: #ifndef _WIN32")
                       : directive_name(i, line, "#ifdef needs a name: #ifdef _WIN32");
    int end = directive_end(stop, line, negated ? "more text behind the #ifndef" : "more text behind the #ifdef");
    if (cond_count >= COND_ROOM) fail(line, "#ifdef inside 32 others");
    conds[cond_count].line = line;
    conds[cond_count].negated = negated;
    conds[cond_count].has_else = 0;
    conds[cond_count].taken = 1;
    cond_count++;
    if (cond_skip == 0) {
        target_asked = 1;
        if (is_defined(i, stop - i) == negated) {
            cond_skip = cond_count;
            conds[cond_count - 1].taken = 0;
        }
    }
    return end;
}

// "#else" (else 0) or "#endif" (else 1) of the last open #ifdef of the file, source[i] behind the word. The index
// behind the line.
int lex_else_endif(int i, int line, int is_endif) {
    i = directive_end(i, line, is_endif ? "more text behind the #endif" : "more text behind the #else");
    if (cond_count <= cond_base) fail(line, is_endif ? "#endif without #ifdef" : "#else without #ifdef");
    if (is_endif) {
        if (cond_skip == cond_count) cond_skip = 0;
        cond_count--;
        return i;
    }
    if (conds[cond_count - 1].has_else) fail(line, "a second #else of one #ifdef");
    conds[cond_count - 1].has_else = 1;
    if (cond_skip == cond_count && !conds[cond_count - 1].taken) cond_skip = 0;
    else if (cond_skip == 0) cond_skip = cond_count;
    return i;
}

// ---------- #if and #elif: a condition the lexer computes ----------
// The condition is read from the source, not from the tokens (its line does not become tokens of the program):
// pp_next reads its next token into pp_kind (PP_END, PP_NUMBER, PP_NAME, PP_OP), pp_value, pp_start and pp_length.
// A name with a #define value is replaced by its value, read in place as C does (#define N 1 + 2 makes N * 3 7); not
// behind defined. A name of cbelle (_WIN32, __CBELLE__) is 1, as gcc defines them; another name is 0, as in C. The
// values are int (C computes with intmax_t, 64 bits). pp_end: the end of the value being read (-1: the line itself),
// pp_back and pp_stop: the place behind a name whose value is read and the end around it; pp_dead > 0: the part is
// not computed (behind a 0 &&, a 1 ||, the other side of ?:), where a division by 0 gives 0.
enum { PP_END = 0, PP_NUMBER = 1, PP_NAME = 2, PP_OP = 3 };
int pp_at = 0, pp_end = -1, pp_line = 0, pp_kind = 0, pp_value = 0, pp_start = 0, pp_length = 0;
int pp_frames = 0, pp_dead = 0;
int pp_back[DEFINE_DEPTH], pp_stop[DEFINE_DEPTH];

// on behind blanks and /* */, out of each value that ends
void pp_blanks() {
    while (1) {
        if (pp_end >= 0 && pp_at >= pp_end) {
            pp_frames--;
            pp_at = pp_back[pp_frames];
            pp_end = pp_stop[pp_frames];
        } else if (source[pp_at] == ' ' || source[pp_at] == '\t') pp_at++;
        else if (source[pp_at] == '/' && source[pp_at + 1] == '*') {
            int k = pp_at + 2;
            while (source[k] != 0 && source[k] != '\n' && source[k] != '\r'
                   && !(source[k] == '*' && source[k + 1] == '/'))
                k++;
            if (source[k] != '*') fail(pp_line, "a comment /* */ in the line of an #if ends on its line");
            pp_at = k + 2;
        } else return;
    }
}

// the next token of the condition; a name with a value is replaced by it when expand is 1
void pp_next(int expand) {
    pp_blanks();
    int c = source[pp_at];
    pp_start = pp_at;
    if (c == 0 || c == '\n' || c == '\r' || (c == '/' && source[pp_at + 1] == '/')) {
        pp_kind = PP_END;
        return;
    }
    if (is_alpha(c)) {
        while (is_name_char(source[pp_at])) pp_at++;
        pp_length = pp_at - pp_start;
        int d = find_define(pp_start, pp_length);
        if (expand && d >= 0 && define_value[d] >= 0) {
            if (pp_frames >= DEFINE_DEPTH) fail(pp_line, "#if: the values of #define inside 16 others");
            pp_back[pp_frames] = pp_at;
            pp_stop[pp_frames] = pp_end;
            pp_frames++;
            pp_at = define_value[d];
            pp_end = define_value_end[d];
            pp_next(1);
            return;
        }
        pp_kind = PP_NAME;
        return;
    }
    pp_kind = PP_NUMBER;
    if (is_digit(c)) {
        unsigned v = 0;
        if (c == '0' && (source[pp_at + 1] == 'x' || source[pp_at + 1] == 'X')) {
            pp_at += 2;
            if (!is_hex(source[pp_at])) fail(pp_line, "#if: 0x without hex digits");
            while (is_hex(source[pp_at])) v = v * 16 + (unsigned)hex_value(source[pp_at++]);
        } else if (c == '0') {
            while (source[pp_at] >= '0' && source[pp_at] <= '7') v = v * 8 + (unsigned)(source[pp_at++] - '0');
        } else {
            while (is_digit(source[pp_at])) v = v * 10 + (unsigned)(source[pp_at++] - '0');
        }
        while (char_in(source[pp_at], "uUlL")) pp_at++;
        if (is_name_char(source[pp_at])) fail(pp_line, "#if: a number with letters behind it");
        pp_value = (int)v;
        return;
    }
    if (c == '\'') {
        // a character: 'a', or an escape as in a string ('\n', '\012', '\x41')
        pp_at++;
        int v = source[pp_at] & 255;
        if (v == '\\') {
            v = escape_value(pp_at + 1, pp_line);
            pp_at = escape_end;
        } else pp_at++;
        if (source[pp_at] != '\'') fail(pp_line, "#if: a character in ' ' (one, or an escape as \\n \\012 \\x41)");
        pp_at++;
        pp_value = v;
        return;
    }
    pp_kind = PP_OP;
    pp_length = 1;
    int d = source[pp_at + 1];
    if ((c == '&' && d == '&') || (c == '|' && d == '|') || (d == '=' && char_in(c, "=!<>")) ||
        (c == '<' && d == '<') || (c == '>' && d == '>'))
        pp_length = 2;
    else if (!char_in(c, "()!~-+*/%<>&|^?:")) fail(pp_line, "#if: a character that is no part of a condition");
    pp_at += pp_length;
}

// the token is one of the operators of the list (each with a blank behind it)
int pp_in(const char *list) {
    if (pp_kind != PP_OP) return 0;
    for (int i = 0; list[i] != 0; i++) {
        int n = 0;
        while (list[i + n] != ' ') n++;
        if (n == pp_length && same_chars(source + pp_start, list + i, n)) return 1;
        i += n;
    }
    return 0;
}

// the operators of each level, the one that binds weakest first (as in C)
const char *pp_operators(int level) {
    if (level == 0) return "|| ";
    if (level == 1) return "&& ";
    if (level == 2) return "| ";
    if (level == 3) return "^ ";
    if (level == 4) return "& ";
    if (level == 5) return "== != ";
    if (level == 6) return "< <= > >= ";
    if (level == 7) return "<< >> ";
    if (level == 8) return "+ - ";
    return "* / % ";
}

int pp_condition();

// a value: a number, a character, (condition), defined NAME, defined(NAME), a name; with ! ~ - + in front
int pp_unary() {
    if (pp_in("! ~ - + ")) {
        int op = source[pp_start];
        pp_next(1);
        int v = pp_unary();
        if (op == '!') return v == 0;
        if (op == '~') return ~v;
        if (op == '-') return (int)(0u - (unsigned)v);
        return v;
    }
    int v = 0;
    if (pp_in("( ")) {
        pp_next(1);
        v = pp_condition();
        if (!pp_in(") ")) fail(pp_line, "#if: \")\" expected");
    } else if (pp_kind == PP_NUMBER) v = pp_value;
    else if (pp_kind == PP_NAME && pp_length == 7 && same_chars(source + pp_start, "defined", 7)) {
        pp_next(0);
        int paren = pp_in("( ");
        if (paren) pp_next(0);
        if (pp_kind != PP_NAME) fail(pp_line, "defined needs a name: defined(_WIN32), defined FAST");
        v = is_defined(pp_start, pp_length);
        if (paren) {
            pp_next(1);
            if (!pp_in(") ")) fail(pp_line, "#if: \")\" expected behind defined(NAME");
        }
    } else if (pp_kind == PP_NAME) {
        // a name without a value: 1 for a name of cbelle (as gcc has _WIN32 1), else 0 (C: a name it does not know)
        if (find_define(pp_start, pp_length) >= 0)
            fail(pp_line, "#if: a name of #define without a value (defined(NAME) asks for it)");
        v = predefined(source + pp_start, pp_length);
    } else if (pp_kind == PP_END) fail(pp_line, "#if: the condition ends too early");
    else fail(pp_line, "#if: a value expected");
    pp_next(1);
    return v;
}

// a op b, op the text at s (one or two characters)
int pp_apply(const char *s, int n, int a, int b) {
    int c = s[0];
    if (n == 2 && s[1] == c && (c == '|' || c == '&')) return c == '|' ? (a != 0 || b != 0) : (a != 0 && b != 0);
    if (n == 2 && c == '<' && s[1] == '<') return (int)((unsigned)a << (b & 31));
    if (n == 2 && c == '>' && s[1] == '>') return a >> (b & 31);
    if (n == 2) {
        if (c == '=') return a == b;
        if (c == '!') return a != b;
        if (c == '<') return a <= b;
        return a >= b;
    }
    if (c == '|') return a | b;
    if (c == '^') return a ^ b;
    if (c == '&') return a & b;
    if (c == '<') return a < b;
    if (c == '>') return a > b;
    if (c == '+') return (int)((unsigned)a + (unsigned)b);
    if (c == '-') return (int)((unsigned)a - (unsigned)b);
    if (c == '*') return (int)((unsigned)a * (unsigned)b);
    if (b == 0) {
        if (pp_dead > 0) return 0;
        fail(pp_line, "#if: a division by 0");
    }
    if (b == -1) return c == '/' ? (int)(0u - (unsigned)a) : 0;
    if (c == '/') return a / b;
    return a % b;
}

// the operators of level and below; behind a 0 && or a 1 || the right side is not computed
int pp_level(int level) {
    if (level > 9) return pp_unary();
    int a = pp_level(level + 1);
    while (pp_in(pp_operators(level))) {
        int at = pp_start, n = pp_length;
        int dead = (level == 0 && a != 0) || (level == 1 && a == 0);
        pp_next(1);
        pp_dead += dead;
        int b = pp_level(level + 1);
        pp_dead -= dead;
        a = pp_apply(source + at, n, a, b);
    }
    return a;
}

// a condition, also c ? a : b
int pp_condition() {
    int c = pp_level(0);
    if (!pp_in("? ")) return c;
    pp_next(1);
    pp_dead += c == 0;
    int a = pp_condition();
    pp_dead -= c == 0;
    if (!pp_in(": ")) fail(pp_line, "#if: ? without its :");
    pp_next(1);
    pp_dead += c != 0;
    int b = pp_condition();
    pp_dead -= c != 0;
    if (c != 0) return a;
    return b;
}

// the condition of the #if or #elif at source[i] (behind the word): 1 or 0; pp_start: the end of its line
int pp_line_value(int i, int line) {
    pp_at = i;
    pp_end = -1;
    pp_frames = 0;
    pp_dead = 0;
    pp_line = line;
    target_asked = 1;
    pp_next(1);
    if (pp_kind == PP_END) fail(line, "#if and #elif need a condition: #if N > 2, #if defined(_WIN32)");
    int v = pp_condition();
    if (pp_kind != PP_END) fail(line, "#if: more text behind the condition");
    return v != 0;
}

// "#if condition" at source[i] (behind the word): its group is read when the condition is not 0; in a group that is
// left out it is not computed. The index behind the line (in a group left out: behind the word).
int lex_if(int i, int line) {
    if (cond_count >= COND_ROOM) fail(line, "#ifdef inside 32 others");
    conds[cond_count].line = line;
    conds[cond_count].negated = 2;         // (an #if: for the message when its #endif is missing)
    conds[cond_count].has_else = 0;
    conds[cond_count].taken = 0;
    cond_count++;
    if (cond_skip > 0) return i;
    if (pp_line_value(i, line)) conds[cond_count - 1].taken = 1;
    else cond_skip = cond_count;
    return pp_start;
}

// "#elif condition" of the last open #if (or #ifdef) of the file: its group is read when no group above was and the
// condition is not 0; it is computed only then. The index behind the line (or behind the word).
int lex_elif(int i, int line) {
    if (cond_count <= cond_base) fail(line, "#elif without #if");
    struct cond *c = &conds[cond_count - 1];
    if (c->has_else) fail(line, "#elif behind the #else of its #if");
    if (cond_skip > 0 && cond_skip < cond_count) return i;      // the group around it is left out
    if (c->taken) {
        cond_skip = cond_count;
        return i;
    }
    if (pp_line_value(i, line)) {
        c->taken = 1;
        cond_skip = 0;
    }
    return pp_start;
}

// A line with # (the # at source[i], at the start of its line): #include "file" (lex_include), the switches #define,
// #if, #elif, #ifdef, #ifndef, #else, #endif, "#pragma target <board>" (lex_target), "#pragma at <address>" (lex_at), or
// "#pragma import <file> [cdecl]": a token TK_PRAGMA, its text the name of the file, its value 1 with cdecl. C ignores
// a #pragma it does not know, so the program stays C. Every other line with # is an error: there is no preprocessor.
// In a group an #ifdef leaves out only the switches #if, #elif, #ifdef, #ifndef, #else, #endif count. The index behind the line,
// or behind the # in a group that is left out.
int lex_directive(int i, int line) {
    const char *form = "no preprocessor: of the lines with # only #include \"file\" and <header>, #define, "
                       "#if, #elif, #ifdef, #ifndef, #else, #endif and #pragma import, target, at, subsystem, dll, "
                       "export";
    for (int b = i - 1; b >= files[line >> LINE_BITS].start && source[b] != '\n' && source[b] != '\r'; b--) {
        if (source[b] != ' ' && source[b] != '\t') {
            if (cond_skip > 0) return i + 1;
            fail(line, "# stands at the start of a line");
        }
    }
    i = skip_blanks(i + 1);
    if (source_word(i, "if")) return lex_if(i + 2, line);
    if (source_word(i, "elif")) return lex_elif(i + 4, line);
    if (source_word(i, "ifdef")) return lex_ifdef(skip_blanks(i + 5), line, 0);
    if (source_word(i, "ifndef")) return lex_ifdef(skip_blanks(i + 6), line, 1);
    if (source_word(i, "else")) return lex_else_endif(i + 4, line, 0);
    if (source_word(i, "endif")) return lex_else_endif(i + 5, line, 1);
    if (cond_skip > 0) return i;
    if (source_word(i, "define")) return lex_define(skip_blanks(i + 6), line);
    if (source_word(i, "include")) return lex_include(skip_blanks(i + 7), line);
    if (!source_word(i, "pragma")) fail(line, form);
    i = skip_blanks(i + 6);
    if (source_word(i, "target")) return lex_target(skip_blanks(i + 6), line);
    if (source_word(i, "at")) return lex_at(skip_blanks(i + 2), line);
    if (source_word(i, "subsystem")) return lex_subsystem(skip_blanks(i + 9), line);
    if (source_word(i, "dll")) {
        make_dll = 1;
        dll_line = line;
        return directive_end(i + 3, line, "more text behind the #pragma");
    }
    if (source_word(i, "export")) {
        add_text_tok(TK_EXPORT, line, i, i + 6);
        return directive_end(i + 6, line, "more text behind the #pragma");
    }
    if (!source_word(i, "import")) fail(line, form);
    i = skip_blanks(i + 6);
    int start = i;
    while (source[i] != 0 && source[i] != ' ' && source[i] != '\t' && source[i] != '\n' && source[i] != '\r') i++;
    if (i == start) fail(line, "#pragma import needs the name of a file: #pragma import user32.dll");
    add_text_tok(TK_PRAGMA, line, start, i);
    i = skip_blanks(i);
    if (source_word(i, "cdecl")) {
        toks[tok_count - 1].value = 1;
        i = skip_blanks(i + 5);
    }
    if (source[i] == '/' && source[i + 1] == '/') return i;
    if (source[i] != 0 && source[i] != '\n' && source[i] != '\r') fail(line, form);
    return i;
}

void lex_value(int d, int line);

// The token at source[i] (a name, a number, a character, a string or an operator), of the line; the index behind
// it. C's const only forbids writing: the word is left out, as inline, register and volatile (hints to a compiler
// that optimizes; cbelle reads and writes each access as it stands). static at the top level is left out too (the
// program is one file for C as well); in a function it stays: the parser makes a global with a local name
// (static_declaration).
// A name with a #define value: the tokens of the value instead.
int lex_token(int i, int line) {
    int c = source[i];
    if (is_alpha(c)) {
        int j = i;
        while (is_name_char(source[j])) j++;
        int n = j - i;
        if (n == 5 && same_chars(source + i, "const", 5)) return j;
        if (n == 6 && same_chars(source + i, "inline", 6)) return j;
        if (n == 8 && (same_chars(source + i, "register", 8) || same_chars(source + i, "volatile", 8))) return j;
        if (n == 6 && lex_depth == 0 && same_chars(source + i, "static", 6)) return j;
        if (define_values > 0) {
            int d = find_define(i, n);
            if (d >= 0 && define_value[d] >= 0) {
                lex_value(d, line);
                return j;
            }
        }
        add_text_tok(TK_NAME, line, i, j);
        return j;
    }
    if (is_digit(c)) return lex_number(i, line);
    if (c == '\'') {
        int p = pool_length;
        if (source[i + 1] == '\'') fail(line, "an empty character");
        i = lex_char(i + 1, line);
        pool_length = p;
        if (source[i] != '\'') fail(line, "a character is one letter between quotes: 'a'");
        add_tok(TK_NUMBER, line, (unsigned)pool[p], 0, 0);
        return i + 1;
    }
    if (c == '"') {
        int p = pool_length;
        i++;
        while (source[i] != '"') i = lex_char(i, line);
        // "abc" "def" is one string, as in C (a long text over several lines): a string right behind a string
        // (only blanks, line ends and comments between them) goes onto it; its text is right behind in the pool
        int k = tok_count - 1;
        if (k >= 0 && toks[k].kind == TK_STRING && toks[k].start + toks[k].length == p)
            toks[k].length += pool_length - p;
        else add_tok(TK_STRING, line, 0, p, pool_length - p);
        return i + 1;
    }
    int n = op_length(source + i);
    if (n == 0) {
        msg_start();
        msg_str("unknown character \"");
        msg_char(c);
        msg_char('"');
        fail(line, message);
    }
    add_text_tok(TK_OP, line, i, i + n);
    if (c == '{') lex_depth++;
    else if (c == '}') lex_depth--;
    return i + n;
}

// the tokens of the value of #define d (source[define_value[d] .. define_value_end[d] - 1]; a /* */ in it is
// skipped) in the place of its name, of the line of the name
void lex_value(int d, int line) {
    if (define_depth == DEFINE_DEPTH) fail(line, "a #define whose value leads back to its name");
    define_depth++;
    int i = define_value[d], end = define_value_end[d];
    while (i < end) {
        if (source[i] == ' ' || source[i] == '\t') i++;
        else if (source[i] == '/' && source[i + 1] == '*') {
            i += 2;
            while (source[i] != '*' || source[i + 1] != '/') i++;
            i += 2;
        } else i = lex_token(i, line);
    }
    define_depth--;
}

// the tokens of file f (its bytes source[files[f].start .. files[f].end - 1]); an #include in it lexes the other file
// in its place
void lex_file(int f) {
    int i = files[f].start, end = files[f].end, line = (f << LINE_BITS) + 1;
    int outer_base = cond_base;
    cond_base = cond_count;
    if (source[i] == 0xEF && source[i + 1] == 0xBB && source[i + 2] == 0xBF) i += 3;
    while (i < end) {
        int c = source[i];
        if (c == '\n' || (c == '\r' && source[i + 1] != '\n')) {
            line++;
            i++;
        } else if (c == ' ' || c == '\t' || c == '\r') i++;
        else if (c == '/' && source[i + 1] == '/') {
            while (i < end && source[i] != '\n' && source[i] != '\r') i++;
        } else if (c == '/' && source[i + 1] == '*') {
            int first = line;
            i += 2;
            while (1) {
                if (i >= end) fail(first, "the comment has no end");
                if (source[i] == '*' && source[i + 1] == '/') break;
                if (source[i] == '\n' || (source[i] == '\r' && source[i + 1] != '\n')) line++;
                i++;
            }
            i += 2;
        } else if (c == '#') i = lex_directive(i, line);
        else if (cond_skip > 0) {
            // a group an #ifdef leaves out: a string or a character up to its quote (a /* in it starts no comment)
            i++;
            if (c == '"' || c == '\'') {
                while (i < end && source[i] != c && source[i] != '\n' && source[i] != '\r') {
                    if (source[i] == '\\' && source[i + 1] != '\n' && source[i + 1] != '\r') i++;
                    i++;
                }
                if (source[i] == c) i++;
            }
        } else i = lex_token(i, line);
    }
    if (cond_count > cond_base) {
        struct cond *last = &conds[cond_count - 1];
        if (last->negated == 2) fail(last->line, "#if without #endif");
        fail(last->line, last->negated ? "#ifndef without #endif" : "#ifdef without #endif");
    }
    cond_base = outer_base;
    file_last_line = line;
}

// the tokens of the program (file 0, the files it includes in their places), then the end
void lex() {
    lex_file(0);
    // twice: the parser looks one token ahead. Their place: the last line of file 0
    add_tok(TK_EOF, file_last_line, 0, 0, 0);
    add_tok(TK_EOF, file_last_line, 0, 0, 0);
}

// ---------- symbols: the first pass (declarations, typedef, struct, enum) ----------
// The first pass reads the top level (constants, globals, arrays, functions) into the table of the symbols. After it
// every name of the top level is known, its kind and type settled; the body of a function is still unread.

// the symbols of the top level, in their order
enum {
    SK_CONST = 0,   // a constant of an enum
    SK_GLOBAL = 1,
    SK_ARRAY = 2,   // int a[n] (type TY_PINT), unsigned a[n] (TY_PU32), char a[n] (TY_PCHAR): the name is the
                    // address of the first one
    SK_FUNC = 3,
    SK_EXTERN = 4,  // a function without a body: one of a DLL (kernel32.dll, or the one of #pragma import above it)
    SK_AT = 5       // a function of the board at an address (#pragma at above it; value: the address)
};
struct sym {
    int kind;
    int name;           // its token, where the name is declared first
    int type;
    int value;          // a constant: its value; a global: its first value; an array with values: their place in
                        // array_bytes
    int high;           // a global long long: the high word of its first value; an array: the bytes of its values
                        // (0: none, all 0 at the start)
    int count;         // an array: the number of its elements
    int first_param, param_count, line;
    int offset;         // a function: its place in the code; a variable of the top level: its place in the data
    int body;           // a function: the token where the function with its body starts; -1: no body
    int dll;            // a function: the token of the #pragma import above it (its DLL); -1: kernel32.dll
    int is_cdecl;       // a function of a DLL: 1 cdecl (the caller takes the arguments off), 0 stdcall
    int varargs;        // a function: 1 if its parameters end with ... (only cdecl)
    int callback;       // a function with a body that Windows calls: __stdcall (windows-x86)
    int exported;       // a function of a DLL with #pragma export above it: in its export table
    int in_function;    // a static variable of a function: 1 (find_sym leaves it out; a local names it)
    int dims, ndims;    // an array of more dimensions (int m[3][4]): its sizes in dim_list from dims on, ndims of them
};
struct sym *syms = 0;
int sym_total = 0, *param_types = 0, param_total = 0;
int params_varargs = 0;     // the parameters parse_params read last end with ...
// the #pragma import read last: its token (-1: none yet, or kernel32.dll), cdecl
int current_dll = -1, current_cdecl = 0;

int is_op(const char *s) {
    return toks[token].kind == TK_OP && tok_is(token, s);
}

int is_word(const char *s) {
    return toks[token].kind == TK_NAME && tok_is(token, s);
}

void expect(const char *s) {
    int t = toks[token].kind;
    if (!((t == TK_OP || t == TK_NAME) && tok_is(token, s))) {
        msg_start();
        msg_str("\"");
        msg_str(s);
        msg_str("\" expected");
        err_msg();
    }
    token++;
}

// the text of token k is one of the words of list (each with a space behind it)
int token_in(int k, const char *list) {
    int i = 0;
    while (list[i] != 0) {
        int j = i;
        while (list[j] != ' ') j++;
        if (j - i == toks[k].length && same_chars(list + i, tok_text(k), j - i)) return 1;
        i = j + 1;
    }
    return 0;
}

// token k is a word of the language
int is_keyword(int k) {
    return token_in(k, "break case char continue default do else enum for goto if int long return short sizeof "
                       "struct switch typedef unsigned void while ");
}

// a type starts at token k: a word of a type or the name of a typedef
int void_func_ptr(int k);

int type_start(int k) {
    return toks[k].kind == TK_NAME &&
           (token_in(k, "int unsigned char struct union long short ") || find_typedef(k) >= 0 ||
            (stdarg && tok_is(k, "va_list")) || void_func_ptr(k));
}

// A pointer to a function, "(*name)(int, char *)" (also "(*name[4])(int)", without a name in a parameter of a
// declaration: "(*)(int)"): declarator_type reads the parameters behind the name first and goes back to the name,
// which the caller reads as any other (expect_name, array_size); at the ")" behind it (fp_close) they jump behind the
// parameters (fp_after, fp_end).
int fp_close = -1, fp_after = -1;

void fp_end() {
    if (token == fp_close) {
        token = fp_after;
        fp_close = -1;
    }
}

// the index of the name token
int expect_name() {
    if (toks[token].kind != TK_NAME || is_keyword(token)) err_here("a name expected");
    token++;
    int k = token - 1;
    // the name of a pointer to a function: on behind its parameters
    if (token == fp_close) fp_end();
    return k;
}

// void (* at k: a pointer to a function without a value
int void_func_ptr(int k) {
    return tok_is(k, "void") && tok_is(k + 1, "(") && tok_is(k + 2, "*");
}

// the type of a variable starts here
int is_type_word() {
    return is_word("int") || is_word("unsigned") || is_word("char") || struct_word(token) || is_word("long") ||
           is_word("short") ||
           find_typedef(token) >= 0 || (stdarg && is_word("va_list")) || void_func_ptr(token);
}

// the struct named by the token at token (declared above it); the token behind it
int struct_named() {
    int k = expect_name(), n = find_struct(k);
    if (n < 0) {
        msg_start();
        msg_str("struct ");
        msg_token(k);
        msg_str(" is not known (a struct is declared above its use)");
        err_msg();
    }
    return n;
}

// "long long" at token (also "long long int"), signed (TY_I64) or behind "unsigned" (TY_U64). long alone (also "long
// int") is an int (TY_I32, TY_U32) where C gives it 32 bits: Windows, the targets of 32 bits, the boards, wasm; on
// linux-x64, linux-arm64 and macOS C gives it 64 bits, there it is an error (same results as gcc on every target).
int parse_long(int sign) {
    if (!tok_is(token + 1, "long")) {
        if (elf64() || macos())
            err_here("long has 64 bits on Linux and macOS of 64 bits, cbelle has it only where it has 32: write int "
                     "(32 bits) or long long (64 bits)");
        token++;
        if (is_word("int")) token++;
        if (sign) return TY_I32;
        return TY_U32;
    }
    if (!wide_target())
        err_here("long long is only on the targets of 64 bits (windows-x64, windows-arm64, linux-x64, linux-arm64, "
                 "macos-x64, macos-arm64)");
    token += 2;
    if (is_word("int")) token++;
    if (sign) return TY_I64;
    return TY_U64;
}

// The words of a type, which the declarators behind them share (int a, *p;): "int" (TY_I32), "unsigned" (TY_U32),
// "long long" (TY_I64), "unsigned long long" (TY_U64), "char" and "unsigned char" (TY_PCHAR: char is unsigned in
// cbelle), "short" and "unsigned short" (TY_I16, TY_U16; also with int behind it), "struct name" (TY_SVAL + its
// number), the name of a typedef (its type); with allow_void also "void" (TY_NONE)
int parse_base(int allow_void) {
    // va_list (#include <stdarg.h>): a char * that walks over the arguments of ..., as gcc has it on x86
    if (stdarg && is_word("va_list")) {
        token++;
        return TY_TCHARP;
    }
    int d = find_typedef(token);
    if (d >= 0) {
        token++;
        return typedef_type[d];
    }
    if (struct_word(token)) {
        token++;
        return struct_val(struct_named());
    }
    if (is_word("int")) {
        token++;
        return TY_I32;
    }
    if (is_word("long")) return parse_long(1);
    if (is_word("short")) {
        token++;
        if (is_word("int")) token++;
        return TY_I16;
    }
    if (is_word("unsigned")) {
        token++;
        if (is_word("long")) return parse_long(0);
        if (is_word("short")) {
            token++;
            if (is_word("int")) token++;
            return TY_U16;
        }
        if (is_word("char")) {
            token++;
            return TY_PCHAR;
        }
        if (is_word("int")) token++;
        return TY_U32;
    }
    if (is_word("char")) {
        token++;
        return TY_PCHAR;
    }
    // void also as the type of the value of a pointer to a function (void (*done)(void))
    if (!(allow_void && is_word("void")) && !void_func_ptr(token))
        err_here("a type expected (int, unsigned, char *, int *, unsigned *)");
    token++;
    return TY_NONE;
}

int plain_declarator(int base);
int parse_type(int allow_void);
int array_type(int base);

// "(int, char *)" of a pointer to a function returning ret: its type
int func_params(int ret) {
    int ps[16];
    int n = 0;
    expect("(");
    if (is_word("void") && tok_is(token + 1, ")")) token++;
    while (!is_op(")")) {
        if (n > 0) expect(",");
        if (is_op("...")) err_here("a pointer to a function with ... is not there");
        if (n == 16) err_here("a pointer to a function has 16 parameters at most");
        int t = parse_type(0);
        if (toks[token].kind == TK_NAME) expect_name();
        if (is_op("[")) {
            // int a[]: a pointer
            if (t == TY_U8) t = TY_PCHAR;
            else t = array_type(t);
            if (t == 0) err_here("an array parameter holds int, unsigned, char, short, long long or pointers");
            while (is_op("[")) {
                while (!is_op("]")) {
                    if (toks[token].kind == TK_EOF) err_here("\"]\" expected");
                    token++;
                }
                token++;
            }
        }
        ps[n] = t;
        n++;
    }
    token++;
    return func_type(ret, n, ps);
}

// "(*name)(...)" at the "(": the type of a pointer to a function returning ret; the token at its name (or behind the
// parameters, when there is none)
int func_declarator(int ret) {
    token += 2;
    int name = token, d = 0;
    while (!(d == 0 && is_op(")"))) {
        if (is_op("[")) d++;
        else if (is_op("]")) d--;
        else if (toks[token].kind == TK_EOF || is_op(";")) err_here("\")\" expected: int (*f)(int)");
        token++;
    }
    int close_at = token;
    token++;
    if (!is_op("(")) err_here("the parameters of the pointer to a function expected: int (*f)(int)");
    int t = func_params(value_type(ret));
    if (close_at == name) return t;
    fp_close = close_at;
    fp_after = token;
    token = name;
    return t;
}

// the type of a declarator with the words base (parse_base): with its "*" a pointer, each further "*" a pointer to
// it. A typedef of a pointer is one already (LPSTR *p: a pointer to a pointer). "(*f)(int)": a pointer to a function.
int declarator_type(int base) {
    fp_close = -1;
    int t = plain_declarator(base);
    if (is_op("(") && tok_is(token + 1, "*")) return func_declarator(t);
    return t;
}

// a struct alone may stand here (B6: a parameter, the value of a function); struct_returns: a function has one
int struct_value_ok = 0, struct_returns = 0;

int plain_declarator(int base) {
    int t = base;
    if (base == TY_TCHARP) t = TY_PCHAR;
    else if (is_struct_val(base)) {
        if (!is_op("*") && struct_value_ok) return base;
        if (!is_op("*"))
            err_here("a struct is used through a pointer here: struct name *p (a struct stands at the top level)");
        token++;
        t = struct_ptr(struct_of(base));
    } else if (base == TY_PCHAR) {
        if (!is_op("*")) return TY_U8;                  // char alone: a variable of 1 byte
        token++;
    } else if (!is_pointer(base)) {
        if (!is_op("*")) return base;
        token++;
        if (base == TY_I32) t = TY_PINT;
        else if (base == TY_I16) t = TY_PI16;
        else if (base == TY_U16) t = TY_PU16;
        else if (base == TY_I64) t = TY_PI64;
        else if (base == TY_U64) t = TY_PU64;
        else t = TY_PU32;
    }
    // each further star: a pointer to it (char **argv)
    while (is_op("*")) {
        token++;
        t = t + TY_DEEP;
    }
    return t;
}

// the pointer to an array of base (int, unsigned, long long, unsigned long long): the type of its name; else 0
int array_type(int base) {
    if (is_pointer(base)) return base + TY_DEEP;      // an array of pointers (char *names[10])
    if (base == TY_I32) return TY_PINT;
    if (base == TY_U32) return TY_PU32;
    if (base == TY_I16) return TY_PI16;
    if (base == TY_U16) return TY_PU16;
    if (base == TY_I64) return TY_PI64;
    if (base == TY_U64) return TY_PU64;
    return 0;
}

// what a pointer of type t points to (not char, not a struct): int, unsigned, long long, unsigned long long
int element_type(int t) {
    if (t == TY_PU32) return TY_U32;
    if (t == TY_PI64) return TY_I64;
    if (t == TY_PU64) return TY_U64;
    return TY_I32;
}

// what *p gives for a pointer p: struct n for a pointer to it, else the element (element_type)
int pointed_to(int t) {
    if (t >= TY_DEEP) return t - TY_DEEP;
    if (has_struct(t)) return struct_val(struct_of(t));
    return element_type(t);
}

// "int", "unsigned", "char *", "int *", "unsigned *", "struct name *"; with allow_void also "void" (TY_NONE)
int parse_type(int allow_void) {
    int base = parse_base(allow_void);
    if (base == TY_NONE) return TY_NONE;
    return declarator_type(base);
}

// symbol s is a function: of the program, of a DLL, of the board at an address
int is_function(int s) {
    return syms[s].kind == SK_FUNC || syms[s].kind == SK_EXTERN || syms[s].kind == SK_AT;
}

// the symbol named by token k, or -1 (not a static variable of a function: its function has it as a local)
int find_sym(int k) {
    for (int i = 0; i < sym_total; i++) {
        if (toks_same(syms[i].name, k) && !syms[i].in_function) return i;
    }
    return -1;
}

// the operators of each level, the one that binds weakest first (as in C); behind the last level the unary ones
enum { UNARY_LEVEL = 8 };

const char *operators_at(int level) {
    if (level == 0) return "| ";
    if (level == 1) return "^ ";
    if (level == 2) return "& ";
    if (level == 3) return "== != ";
    if (level == 4) return "< <= > >= ";
    if (level == 5) return "<< >> ";
    if (level == 6) return "+ - ";
    return "* / % ";
}

int const_expr();

int sizeof_operand();

int is_op_at(int k, const char *s);

int values_count(int k);
int values_count_rows(int k, int row);

// sizeof(type) at token: 4 for int, unsigned and each pointer, 8 for long long, 1 for char, the bytes of a struct
// (struct name); without a type word in the parentheses the size of an expression (sizeof_operand: sizeof x,
// sizeof(p[0]))
int parse_sizeof() {
    token++;
    int k = token + 1;
    if (!is_op("(") || !type_start(k)) return sizeof_operand();
    expect("(");
    int n = 4, d = find_typedef(token);
    if (is_word("unsigned") && tok_is(token + 1, "char") && tok_is(token + 2, ")")) token++;
    if (d >= 0 && tok_is(token + 1, ")")) {
        // the name of a typedef alone: the size of its type (a struct whole)
        int t = typedef_type[d];
        token++;
        if (is_struct_val(t)) n = sdefs[struct_of(t)].size;
        else if (t == TY_PCHAR) n = 1;
        else if (short_base(t)) n = 2;
        else if (wide_type(t)) n = 8;
    } else if (is_word("char") && tok_is(token + 1, ")")) {
        token++;
        n = 1;
    } else if (struct_word(token) && !tok_is(token + 2, "*")) {
        token++;
        n = sdefs[struct_named()].size;
    } else {
        // short and unsigned short alone: 2 bytes
        int base = parse_base(0);
        if (short_base(base) && is_op(")")) n = 2;
        else if (wide_type(declarator_type(base))) n = 8;
    }
    expect(")");
    return n;
}

int const_primary() {
    if (is_word("sizeof")) return parse_sizeof();
    if (toks[token].kind == TK_NUMBER) {
        if (toks[token].wide) err_here("a number of 64 bits in a constant (a constant is an int)");
        token++;
        return toks[token - 1].value;
    }
    if (is_op("(")) {
        token++;
        int v = const_expr();
        expect(")");
        return v;
    }
    if (is_op("-")) {
        token++;
        return -const_primary();
    }
    if (is_op("~")) {
        token++;
        return ~const_primary();
    }
    if (toks[token].kind == TK_NAME) {
        int s = find_sym(token);
        if (s < 0 || syms[s].kind != SK_CONST) err_name(token, " is no constant (a constant stands above its use)");
        token++;
        return syms[s].value;
    }
    err_here("a constant expected");
    return 0;
}

// a and b with operator token op between them
int const_apply(int op, int a, int b) {
    if (tok_is(op, "|")) return a | b;
    if (tok_is(op, "^")) return a ^ b;
    if (tok_is(op, "&")) return a & b;
    if (tok_is(op, "==")) return a == b;
    if (tok_is(op, "!=")) return a != b;
    if (tok_is(op, "<")) return a < b;
    if (tok_is(op, "<=")) return a <= b;
    if (tok_is(op, ">")) return a > b;
    if (tok_is(op, ">=")) return a >= b;
    if (tok_is(op, "<<")) return a << (b & 31);
    if (tok_is(op, ">>")) return a >> (b & 31);
    if (tok_is(op, "+")) return a + b;
    if (tok_is(op, "-")) return a - b;
    if (tok_is(op, "*")) return a * b;
    if (b == 0) err_here("division by 0");
    if (tok_is(op, "/")) return a / b;
    return a % b;
}

// the constant operands of level (and the stronger ones behind it) with its operators between them
int const_level(int level) {
    if (level == UNARY_LEVEL) return const_primary();
    int r = const_level(level + 1);
    while (toks[token].kind == TK_OP && token_in(token, operators_at(level))) {
        int op = token;
        token++;
        int b = const_level(level + 1);
        r = const_apply(op, r, b);
    }
    return r;
}

// an expression of numbers and constants, computed here: the value of a constant, the size of an array
int const_expr() {
    return const_level(0);
}

// a new symbol behind the others
int new_sym(int k, int kind, int line) {
    if (find_sym(k) >= 0) fail_name(line, k, " is there twice");
    if (find_typedef(k) >= 0) fail_name(line, k, " is the name of a typedef above");
    int s = sym_total;
    syms = (struct sym *)ensure_room((char *)syms, s, sizeof(struct sym));
    syms[s].dll = -1;
    syms[s].is_cdecl = 0;
    syms[s].varargs = 0;
    syms[s].kind = kind;
    syms[s].name = k;
    syms[s].type = TY_NONE;
    syms[s].value = 0;
    syms[s].high = 0;
    syms[s].count = 0;
    syms[s].first_param = param_total;
    syms[s].param_count = 0;
    syms[s].line = line;
    syms[s].offset = -1;
    syms[s].body = -1;
    syms[s].in_function = 0;
    syms[s].dims = 0;
    syms[s].ndims = 0;
    syms[s].exported = 0;
    sym_total++;
    return s;
}

// "(int a, char *s)" of a function, also "()" and "(void)": the types onto param_types, their number. A declaration
// without a body may leave the names out. "(char *format, ...)": params_varargs.
int parse_params() {
    expect("(");
    int n = 0;
    params_varargs = 0;
    if (is_word("void") && tok_is(token + 1, ")")) token++;
    while (!is_op(")")) {
        if (n > 0) expect(",");
        if (is_op("...")) {
            if (n == 0) err_here("... comes behind a parameter: int printf(char *format, ...)");
            token++;
            if (!is_op(")")) err_here("... is the last parameter");
            params_varargs = 1;
            break;
        }
        struct_value_ok = 1;
        int t = parse_type(0);
        struct_value_ok = 0;
        param_types = ensure_room_int(param_types, param_total);
        param_types[param_total] = t;
        param_total++;
        if (toks[token].kind == TK_NAME) expect_name();
        if (is_op("[")) {
            // int a[], int m[][4], int m[3][4]: a pointer to the first element (the body reads the sizes)
            if (t == TY_U8) t = TY_PCHAR;
            else t = array_type(t);
            if (t == 0) err_here("an array parameter holds int, unsigned, char, short, long long or pointers");
            param_types[param_total - 1] = t;
            while (is_op("[")) {
                while (!is_op("]")) {
                    if (toks[token].kind == TK_EOF) err_here("\"]\" expected");
                    token++;
                }
                token++;
            }
        }
        n++;
    }
    token++;
    return n;
}

// from a "{" to its "}"; the first pass jumps over the body of a function (the second pass reads it)
void skip_braced_block() {
    if (!is_op("{")) err_here("\"{\" or \";\" expected");
    int d = 0;
    while (1) {
        if (is_op("{")) d++;
        else if (is_op("}")) d--;
        else if (toks[token].kind == TK_EOF) err_here("the block has no end");
        token++;
        if (d == 0) break;
    }
}

// the library of the functions without a body when no #pragma import names one: kernel32.dll, on Linux libc.so.6
const char *default_dll() {
    if (elf()) return "libc.so.6";
    if (wasm()) return "wasi_snapshot_preview1";
    if (macos()) return "/usr/lib/libSystem.B.dylib";
    return "kernel32.dll";
}

// the function that ends the program, which its start calls after main: ExitProcess, on Linux and macOS exit of the
// libc (it writes what stdio still holds)
const char *exit_name() {
    if (libc_os()) return "exit";
    if (wasm()) return "proc_exit";
    return "ExitProcess";
}

// the name of a function the start calls that the source does not declare: -1 the end (exit_name), -2 mallopt (Linux
// on x64: malloc keeps its blocks in the heap of brk, below 2 GB)
const char *hidden_name(int h) {
    if (h == -2) return "mallopt";
    return exit_name();
}

// the token k (of a #pragma import) names the library of default_dll, in any case of the letters
int is_kernel32(int k) {
    const char *s = default_dll(), *t = tok_text(k);
    int n = str_len(s);
    if (toks[k].length != n) return 0;
    for (int i = 0; i < n; i++) {
        int c = t[i];
        if (c >= 'A' && c <= 'Z') c += 32;
        if (c != s[i]) return 0;
    }
    return 1;
}

// the DLLs of two #pragma import tokens are the same (-1: kernel32.dll)
int same_dll(int a, int b) {
    if (a < 0 || b < 0) return a == b;
    return toks_same(a, b);
}

// The head of a function (its type t and name k are read, it starts at token start), then ";" or its body. A function
// may be declared several times, each time the same.
// __stdcall in the head of a function (int __stdcall WndProc(...)): skipped, 1; else 0. Only for Windows.
int skip_stdcall() {
    if (!tok_is(token, "__stdcall")) return 0;
    if (!windows()) err_here("__stdcall: only for a program for Windows (a function that Windows calls)");
    token++;
    return 1;
}

void declare_function(int start, int t, int k, int line) {
    int s = find_sym(k), first = param_total, n = parse_params();
    if (s < 0) {
        s = new_sym(k, SK_FUNC, line);
        syms[s].type = t;
        syms[s].first_param = first;
        syms[s].param_count = n;
        syms[s].varargs = params_varargs;
        syms[s].dll = current_dll;
        syms[s].is_cdecl = current_cdecl;
    } else {
        // the DLL counts only between declarations without a body (a body makes it a function of the program)
        int body = is_op("{") || syms[s].body >= 0;
        int same = syms[s].kind == SK_FUNC && syms[s].type == t && syms[s].param_count == n &&
            syms[s].varargs == params_varargs &&
            (body || (same_dll(syms[s].dll, current_dll) && syms[s].is_cdecl == current_cdecl));
        for (int i = 0; same && i < n; i++) same = param_types[syms[s].first_param + i] == param_types[first + i];
        if (!same) fail_name(line, k, " is declared in another way above");
        param_total = first;
    }
    if (is_op(";")) {
        token++;
        return;
    }
    if (syms[s].body >= 0) fail_name(line, k, " has two bodies");
    syms[s].body = start;
    skip_braced_block();
}

// enum { A = 1, B, C = A + 5 }; the constants; one without a value is the one before it + 1
void parse_enum() {
    token++;
    expect("{");
    int v = 0;
    while (!is_op("}")) {
        int line = toks[token].line, k = expect_name();
        if (is_op("=")) {
            token++;
            v = const_expr();
        }
        int s = new_sym(k, SK_CONST, line);
        syms[s].type = TY_NUMBER;
        syms[s].value = v;
        v++;
        if (!is_op("}")) expect(",");
    }
    token++;
    expect(";");
}

// "[n]" behind the name of an array (of the top level, or a field): n, at least 1
int array_size() {
    expect("[");
    int n = const_expr();
    if (n <= 0) err_here("an array has at least one element");
    expect("]");
    fp_end();
    return n;
}

// The sizes of the arrays of more dimensions (int m[3][4]: 3, 4), those of each one behind the other: an array names
// the first one (dims) and their number (ndims). Its type is that of an array of all its elements (12 int), so it lies
// in the data and in the frame as one; an index goes through the sizes (m[i][j]: element i * 4 + j).
int *dim_list = 0;
int dim_total = 0;
int dims_n = 1;             // parse_more_dims: the number of the sizes
int dims_inner = 1;         // parse_more_dims: the product of the sizes behind the first one

// the elements behind index i (from 0) of an array of nd sizes from dim_list[d] on: the product of the sizes behind i
int dims_below(int d, int nd, int i) {
    int p = 1;
    for (int j = i + 1; j < nd; j++) p = p * dim_list[d + j];
    return p;
}

// the sizes behind the first one (the [4][5] behind int m[3]; first: the first one, 0 when it is open, int m[][4]):
// all into dim_list, their place there; dims_n their number (1: there are none, nothing is stored), dims_inner the
// product of those behind the first
int parse_more_dims(int first) {
    dims_n = 1;
    dims_inner = 1;
    if (!is_op("[")) {
        fp_end();
        return 0;
    }
    int d = dim_total;
    dim_list = ensure_room_int(dim_list, dim_total);
    dim_list[dim_total] = first;
    dim_total++;
    while (is_op("[")) {
        int n = array_size();
        dim_list = ensure_room_int(dim_list, dim_total);
        dim_list[dim_total] = n;
        dim_total++;
        dims_n++;
        dims_inner = dims_inner * n;
    }
    return d;
}

// a field with a second size (int m[3][4]): not there yet
void no_field_dims() {
    if (is_op("[")) err_here("an array of more dimensions is not a field yet: int m[12], m[i * 4 + j]");
}

// field f has 8 bytes (a long long, unsigned long long) or is an array of them: on a multiple of 8 in its struct
int eight_byte_field(int f) {
    int t = fdefs[f].type;
    return wide_type(t) || (fdefs[f].count > 0 && (t == TY_PI64 || t == TY_PU64));
}

// struct n has a field of 8 bytes: its size and its place in the data are multiples of 8 (as Windows and Linux lay
// it out)
int eight_byte_struct(int n) {
    for (int f = sdefs[n].first; f < sdefs[n].first + sdefs[n].fields; f++) {
        if (eight_byte_field(f)) return 1;
    }
    return 0;
}

// a local of base (long long, a struct with one of 8 bytes) lies on a multiple of 8 in the frame
int eight_byte_base(int base) {
    return wide_type(base) || (is_struct_val(base) && eight_byte_struct(struct_of(base)));
}

// the slots of 4 bytes of a local array of count elements of base (int, unsigned, long long, char, struct name), of
// a struct (count 0)
int block_slots(int base, int count) {
    if (is_struct_val(base) && count == 0) return sdefs[struct_of(base)].words;
    if (is_struct_val(base)) return (count * sdefs[struct_of(base)].size + 3) / 4;
    if (base == TY_PCHAR) return (count + 3) / 4;
    if (short_base(base)) return (2 * count + 3) / 4;
    if (wide_type(base)) return 2 * count;
    return count;
}

// The slots the arrays and structs of the declaration from token k on have beyond the one type_words_in_body counts
// for each declarator (and one to align one of 8 bytes); 0 for a declaration without them, so the frame of such a
// function stays as it was. A declaration that is wrong gets its message later.
int block_slots_beyond(int k) {
    int keep = token, n = 0;
    token = k;
    if (struct_word(token) && find_struct(token + 1) < 0) {
        token = keep;
        return 0;
    }
    int base = parse_base(0);
    while (1) {
        int stars = 0;
        while (is_op("*")) {
            stars++;
            token++;
        }
        if (toks[token].kind != TK_NAME) break;
        token++;
        if (is_op("[") || (stars == 0 && is_struct_val(base))) {
            int count = 0;
            if (is_op("[")) {
                token++;
                int open_first = is_op("]") && (is_op_at(token + 1, "=") || is_op_at(token + 1, "["));
                if (!open_first) count = const_expr();
                // the sizes behind the first one (int m[3][4]): all the elements
                int inner = 1;
                while (is_op("]") && is_op_at(token + 1, "[")) {
                    token += 2;
                    inner = inner * const_expr();
                }
                if (open_first) count = values_count_rows(token + 1, inner);
                else count = count * inner;
                if (count < 1) count = 1;
            }
            // an array of pointers: a word each
            if (stars > 0) n += count - 1;
            else n += block_slots(base, count) - 1 + eight_byte_base(base);
        }
        // on to the "," or ";" behind the declarator
        int depth = 0;
        while (toks[token].kind != TK_EOF) {
            if (is_op("(") || is_op("[") || is_op("{")) depth++;
            else if (is_op(")") || is_op("]") || is_op("}")) {
                if (depth == 0) break;
                depth--;
            } else if (depth == 0 && (is_op(",") || is_op(";"))) break;
            token++;
        }
        if (!is_op(",")) break;
        token++;
    }
    token = keep;
    return n;
}

// field f of type t (its count elements, bytes bytes; access as in fdef) into struct n, on the next multiple of step
void add_field(int n, int f, int t, int count, int bytes, int step, int access) {
    for (int i = sdefs[n].first; i < field_total; i++) {
        if (toks_same(fdefs[i].name, f)) fail_name(toks[f].line, f, " is a field of the struct already");
    }
    fdefs = (struct fdef *)ensure_room((char *)fdefs, field_total, sizeof(struct fdef));
    fdefs[field_total].name = f;
    fdefs[field_total].type = t;
    fdefs[field_total].count = count;
    fdefs[field_total].access = access;
    int at = (sdefs[n].size + step - 1) / step * step;
    if (sdefs[n].is_union) at = 0;
    fdefs[field_total].bytes = at;
    fdefs[field_total].offset = at / 4;
    field_total++;
    sdefs[n].fields++;
    if (at + bytes > sdefs[n].size) sdefs[n].size = at + bytes;
    if (step > sdefs[n].align) sdefs[n].align = step;
}

int struct_body(int k);

// struct name { fields }; each field "type name;" or "type name[n];" (int, unsigned, char, short, long long, a
// pointer), several behind one type (int x, y;). A field may point to its own struct (struct node *next;): the struct
// is known from its name on.
void parse_struct() {
    token++;
    int k = expect_name();
    if (find_struct(k) >= 0) fail_name(toks[k].line, k, ": the struct is there twice");
    struct_body(k);
    expect(";");
}

// The fields of a new struct, from its "{" to behind its "}"; its number. k: the token of its name; -1 for a struct
// without a name (typedef struct { ... } NAME;), whose name is its "{" until the typedef gives it NAME (a "{" is no
// name: find_struct does not find it before).
int struct_body(int k) {
    int line = toks[token].line;
    int n = struct_total;
    if (n >= TY_SVAL - TY_SPTR) err_here("too many structs");
    sdefs = (struct sdef *)ensure_room((char *)sdefs, n, sizeof(struct sdef));
    sdefs[n].name = k;
    if (k < 0) sdefs[n].name = token;
    sdefs[n].words = 0;
    sdefs[n].size = 0;
    sdefs[n].align = 1;
    sdefs[n].first = field_total;
    sdefs[n].fields = 0;
    // union u { ... }: the word in front of the name (or of the "{")
    int kw = token - 1;
    if (k >= 0) kw = k - 1;
    sdefs[n].is_union = tok_is(kw, "union");
    struct_total++;
    expect("{");
    while (!is_op("}")) {
        if (toks[token].kind == TK_EOF) err_here("\"}\" expected");
        int base = parse_base(0);
        while (1) {
            int t = 0, f = 0, count = 0, bytes = 4, step = 4, access = 0;
            if ((base == TY_PCHAR || short_base(base)) && !is_op("*") && !is_op("(")) {
                // char c, short s alone (read as an int); char name[n], short a[n]: n elements of 1 or 2 bytes
                f = expect_name();
                step = 1;
                if (short_base(base)) step = 2;
                if (is_op("[")) {
                    t = TY_PCHAR;
                    if (short_base(base)) t = array_type(base);
                    count = array_size();
                    no_field_dims();
                    bytes = count * step;
                } else {
                    // (as access_size: 1 a char, 2 an unsigned short, 3 a short)
                    t = TY_I32;
                    bytes = step;
                    access = 1;
                    if (base == TY_U16) access = 2;
                    if (base == TY_I16) access = 3;
                }
            } else {
                t = declarator_type(base);
                f = expect_name();
                if (wide_type(t)) {
                    bytes = 8;
                    step = 8;
                }
                if (is_op("[")) {
                    if (array_type(t) == 0) err_here("an array holds int, unsigned or char");
                    t = array_type(t);
                    count = array_size();
                    no_field_dims();
                    bytes = count * bytes;
                    if (t == TY_PI64 || t == TY_PU64) step = 8;
                }
            }
            add_field(n, f, t, count, bytes, step, access);
            if (!is_op(",")) break;
            token++;
        }
        expect(";");
    }
    token++;
    if (sdefs[n].fields == 0 && k < 0) fail(line, "a struct has at least one field");
    if (sdefs[n].fields == 0) fail_name(toks[k].line, k, ": a struct has at least one field");
    sdefs[n].size = (sdefs[n].size + sdefs[n].align - 1) / sdefs[n].align * sdefs[n].align;
    sdefs[n].words = (sdefs[n].size + 3) / 4;
    return n;
}

// "typedef <type> NAME;" at the top level (also several: typedef unsigned DWORD, *LPDWORD;): from here on NAME stands
// for the type, a word of a type with or without * (int, unsigned, unsigned char, char *, long long, struct name, the
// name of another typedef). "typedef struct [name] { fields } NAME;" declares the struct too; without a name the
// struct is called NAME (also behind struct). Not there: a typedef of an array or a function.
void parse_typedef() {
    token++;
    int base = 0, anonymous = -1;
    if (struct_word(token) && tok_is(token + 1, "{")) {
        token++;
        anonymous = struct_body(-1);
        base = struct_val(anonymous);
    } else if (struct_word(token) && tok_is(token + 2, "{")) {
        token++;
        int k = expect_name();
        if (find_struct(k) >= 0) fail_name(toks[k].line, k, ": the struct is there twice");
        base = struct_val(struct_body(k));
    } else base = parse_base(0);
    while (1) {
        int t = base;
        if (is_op("*") || is_op("(") || base == TY_TCHARP || (base != TY_PCHAR && is_pointer(base))) {
            t = declarator_type(base);
            if (t == TY_PCHAR) t = TY_TCHARP;
        }
        int k = expect_name();
        if (is_op("[") || is_op("(")) err_here("a typedef of an array or a function is not there");
        if (anonymous >= 0) {
            sdefs[anonymous].name = k;
            anonymous = -1;
        }
        int d = find_typedef(k);
        if (d >= 0 && typedef_type[d] != t) fail_name(toks[k].line, k, ": a second typedef with another type");
        if (find_sym(k) >= 0) fail_name(toks[k].line, k, " is declared above as something else");
        if (d < 0) {
            typedef_name = ensure_room_int(typedef_name, typedef_count);
            typedef_type = ensure_room_int(typedef_type, typedef_count);
            typedef_name[typedef_count] = k;
            typedef_type[typedef_count] = t;
            typedef_count++;
        }
        if (!is_op(",")) break;
        token++;
    }
    expect(";");
}

// a value of a long long (a global's first one, an element of an array): a number of 64 bits, also with - in front,
// else a constant (an int) widened with its sign; its low word into wide_low, its high word into wide_high
unsigned wide_low = 0, wide_high = 0;

void wide_value() {
    int neg = is_op("-") && toks[token + 1].kind == TK_NUMBER && toks[token + 1].wide;
    if (neg) token++;
    if (toks[token].kind == TK_NUMBER && toks[token].wide) {
        unsigned v = (unsigned)toks[token].value, high = (unsigned)toks[token].high;
        token++;
        if (neg) {
            // the two words negated: ~x + 1, the carry of the low word into the high one
            high = ~high;
            if (v == 0) high++;
            v = ~v + 1;
        }
        wide_low = v;
        wide_high = high;
        return;
    }
    int v = const_expr();
    wide_low = (unsigned)v;
    wide_high = 0;
    if (v < 0) wide_high = 0xFFFFFFFF;
}

// the first value of the global long long s (behind its "="): its low word into value, its high word into high
void wide_global_value(int s) {
    wide_value();
    syms[s].value = (int)wide_low;
    syms[s].high = (int)wide_high;
}

// The values of the arrays with values (int t[] = {1, 2, 3}; char s[] = "abc";), their bytes one behind the other
// (little endian, as every target stores them): those of a global array go into the data of the file, those of a
// local one into the code that stores them at its declaration.
char *array_bytes = 0;
int array_bytes_length = 0;

void array_byte(int b) {
    array_bytes = ensure_room_byte(array_bytes, array_bytes_length);
    array_bytes[array_bytes_length] = b;
    array_bytes_length++;
}

// the n bytes of value v
void array_value(unsigned v, int n) {
    for (int i = 0; i < n; i++) {
        array_byte((int)(v & 255));
        v >>= 8;
    }
}

// the token k is the operator s (not a string or a character with its text)
int is_op_at(int k, const char *s) {
    return toks[k].kind == TK_OP && tok_is(k, s);
}

// the number of the values behind the "=" at token k: the elements of { ... }, the characters of a string and its 0
// (int t[] = {...}: the size of the array; the first pass needs it for the frame before the values are read)
int values_count(int k) {
    k++;
    if (toks[k].kind == TK_STRING) return toks[k].length + 1;
    if (!is_op_at(k, "{")) return 0;
    int n = 0, item = 0, depth = 0;
    k++;
    while (toks[k].kind != TK_EOF && !(depth == 0 && is_op_at(k, "}"))) {
        if (is_op_at(k, "(") || is_op_at(k, "[") || is_op_at(k, "{")) depth++;
        else if (is_op_at(k, ")") || is_op_at(k, "]") || is_op_at(k, "}")) depth--;
        if (depth == 0 && is_op_at(k, ",")) {
            n++;
            item = 0;
        } else item = 1;
        k++;
    }
    return n + item;
}

// values_count of an array of more dimensions with row elements behind its first index (int m[][3] = {{1, 2}, {3}}:
// 6): an inner { } (or a string, a row of chars) takes a whole row from a multiple of row on, the rest one element
int values_count_rows(int k, int row) {
    if (row == 1) return values_count(k);
    k++;
    if (!is_op_at(k, "{")) return 0;
    k++;
    int n = 0;
    while (toks[k].kind != TK_EOF && !is_op_at(k, "}")) {
        if (is_op_at(k, "{") || toks[k].kind == TK_STRING) n = (n + row - 1) / row * row + row;
        else n++;
        // on to the "," or the "}" behind the value
        int depth = 0;
        while (toks[k].kind != TK_EOF && !(depth == 0 && (is_op_at(k, ",") || is_op_at(k, "}")))) {
            if (is_op_at(k, "(") || is_op_at(k, "[") || is_op_at(k, "{")) depth++;
            else if (is_op_at(k, ")") || is_op_at(k, "]") || is_op_at(k, "}")) depth--;
            k++;
        }
        if (is_op_at(k, ",")) k++;
    }
    return (n + row - 1) / row * row;
}

// A string as the value of a pointer of the top level (char *msg = "hi"; char *names[] = {"a", "b"}): its word in the
// data is 0, and main stores the address of the string there at its start, with the code of names[1] = "b"
// (emit_pointer_values); so each back end puts the address in as it does in code. values_sym: the symbol whose values
// are read; static_now: a static of a function is read (there it is not there yet).
struct pointer_value {
    int sym, index, string;
};
struct pointer_value *pointer_values = 0;
int pointer_value_count = 0;
int values_sym = -1;
int static_now = 0;
// the sizes of the array whose values are read (dims, ndims as in struct sym; values_nd 0: one dimension)
int values_dims = 0, values_nd = 0;

int func_type_of(int s);

// the name of a function at token as the value of a pointer to a function of type want (at the top level: main puts
// its address in, as a string's)
void func_value_check(int want) {
    int f = find_sym(token);
    if (f < 0 || !is_function(f)) err_here("the name of a function of the program expected: op ops[] = {add, sub}");
    int got = func_type_of(f);
    if (got != want) {
        msg_token_start(token);
        msg_str(": ");
        msg_type(want);
        msg_str(" wanted, ");
        msg_type(got);
        msg_str(" given");
        err_msg();
    }
}

// the string (or the name of a function) at token as the value of element index of the global values_sym (k: its
// name, for a message)
void add_pointer_value(int k, int index) {
    if (static_now)
        err_name(k, ": a string as the value of a static pointer is not there yet (at the top level it is)");
    pointer_values = (struct pointer_value *)ensure_room((char *)pointer_values, pointer_value_count,
                                                         sizeof(struct pointer_value));
    pointer_values[pointer_value_count].sym = values_sym;
    pointer_values[pointer_value_count].index = index;
    pointer_values[pointer_value_count].string = token;
    pointer_value_count++;
    token++;
}

// the values of array k (its name token) of type t (TY_PCHAR, TY_PINT, TY_PU32, TY_PI64, TY_PU64) with count
// elements behind its "=" (count 0: as many as there are): their bytes behind array_bytes, the rest of the array 0;
// its count. A value is a constant, as at the top level of C (also in a local char array; a local array of int,
// unsigned or long long takes any expression: local_block); a char array also takes a string (char s[] = "abc": 4
// elements; char s[3] = "abc": without the 0, as in C).
// an element 0 of size bytes behind array_bytes
void zero_value(int size) {
    if (size == 8) {
        array_value(0, 4);
        array_value(0, 4);
    } else array_value(0, size);
}

// elements 0 behind the n elements of array_bytes up to a multiple of row: the new n
int values_pad(int n, int row, int size) {
    while (n % row != 0) {
        zero_value(size);
        n++;
    }
    return n;
}

// The values in { } at token of array k (type t, elements of size bytes) on level (0 the whole array; of the sizes
// values_dims, values_nd): each a constant, or on an inner level an inner { } (a char array also a string) that takes
// a row from a multiple of its size, the rest of the row 0, as in C. limit: the elements there are room for (0: any),
// at: the element of the whole array the first one is.
// Their bytes behind array_bytes; the number of the elements.
int values_in_braces(int k, int t, int size, int level, int limit, int at) {
    if (!is_op("{")) err_name(k, ": the values of an array stand in { }: int t[] = {1, 2, 3}");
    token++;
    int n = 0, row = 1;
    if (values_nd > 1 && level + 1 < values_nd) row = dims_below(values_dims, values_nd, level);
    while (!is_op("}")) {
        if (limit > 0 && n >= limit) err_name(k, ": more values than elements");
        int string_row = t == TY_PCHAR && toks[token].kind == TK_STRING && level + 2 == values_nd;
        if (row > 1 && (is_op("{") || string_row)) {
            n = values_pad(n, row, size);
            if (limit > 0 && n >= limit) err_name(k, ": more values than elements");
            int m = 0;
            if (string_row) {
                int s = token, length = toks[s].length;
                if (length > row) err_name(k, ": the string is longer than the array");
                for (int i = 0; i < length; i++) array_byte(pool[toks[s].start + i]);
                token++;
                m = length;
            } else m = values_in_braces(k, t, size, level + 1, row, at + n);
            if (m == 0) {
                zero_value(size);
                m = 1;
            }
            n = values_pad(n + m, row, size);
        } else {
            if (t == TY_PCHAR + TY_DEEP && toks[token].kind == TK_STRING) {
                // a string in an array of char *: main puts its address in
                add_pointer_value(k, at + n);
                array_value(0, 4);
            } else if (t >= TY_DEEP && is_func_ptr(t - TY_DEEP) && toks[token].kind == TK_NAME) {
                // a function in an array of pointers to functions: main puts its address in
                func_value_check(t - TY_DEEP);
                add_pointer_value(k, at + n);
                array_value(0, 4);
            } else if (size == 8) {
                wide_value();
                array_value(wide_low, 4);
                array_value(wide_high, 4);
            } else array_value((unsigned)const_expr(), size);
            n++;
        }
        if (!is_op(",")) break;
        token++;
    }
    expect("}");
    return n;
}

int array_values(int k, int t, int count) {
    expect("=");
    if (has_struct(t)) err_name(k, ": a struct gets its values one by one (there is no = { ... } for it yet)");
    int size = 4, n = 0, start = array_bytes_length;
    if (t == TY_PCHAR) size = 1;
    if (short_pointer(t)) size = 2;
    if (t == TY_PI64 || t == TY_PU64) size = 8;
    if (toks[token].kind == TK_STRING) {
        if (t != TY_PCHAR) err_name(k, ": a string is the value of a char array only: char s[] = \"abc\"");
        int s = token, length = toks[s].length;
        token++;
        if (count > 0 && length > count) err_name(k, ": the string is longer than the array");
        for (int i = 0; i < length; i++) array_byte(pool[toks[s].start + i]);
        n = length;
    } else n = values_in_braces(k, t, size, 0, count, 0);
    // an open first size of an array of more dimensions: whole rows
    if (count == 0 && values_nd > 1) n = values_pad(n, dims_below(values_dims, values_nd, 0), size);
    if (count == 0) count = n + (t == TY_PCHAR && toks[token - 1].kind == TK_STRING);
    if (count == 0) err_name(k, ": an array has at least one element");
    while (array_bytes_length < start + count * size) array_byte(0);
    return count;
}

// "[n]" of the array of symbol s, or "[]" with values behind it; its values behind "=": their place in array_bytes
// (value) and the number of their bytes (high; 0: an array without values, all 0 at the start)
void parse_array_size(int s) {
    syms[s].kind = SK_ARRAY;
    int open_first = is_op_at(token + 1, "]") &&
                     (is_op_at(token + 2, "=") || is_op_at(token + 2, "[") || token + 2 == fp_close);
    if (open_first) {
        token += 2;
        syms[s].count = 0;
    } else syms[s].count = array_size();
    // int m[3][4]: 12 elements, the sizes at the symbol
    int d = parse_more_dims(syms[s].count);
    if (dims_n > 1) {
        syms[s].dims = d;
        syms[s].ndims = dims_n;
        syms[s].count = syms[s].count * dims_inner;
        if (open_first && !is_op("=")) err_here("an open first size takes values: int m[][2] = {{1, 2}, {3, 4}}");
    }
    if (is_op("=")) {
        syms[s].value = array_bytes_length;
        values_sym = s;
        values_dims = syms[s].dims;
        values_nd = syms[s].ndims;
        syms[s].count = array_values(syms[s].name, syms[s].type, syms[s].count);
        values_nd = 0;
        syms[s].high = array_bytes_length - syms[s].value;
        if (syms[s].ndims > 1) dim_list[d] = syms[s].count / dims_below(d, syms[s].ndims, 0);
    }
}

// one declarator of a variable of the top level behind the words base of its type (in line): int x = 5, char *p,
// int a[10], unsigned u[4], char text[80], struct node g, struct node a[n], unsigned *sio = (unsigned *)0xD0000000
// function s has a struct as a parameter or as its value (B6)
int struct_value_of(int s) {
    if (!is_function(s)) return 0;
    if (is_struct_val(syms[s].type)) return 1;
    for (int i = 0; i < syms[s].param_count; i++) {
        if (is_struct_val(param_types[syms[s].first_param + i])) return 1;
    }
    return 0;
}

void global_declarator(int base, int line) {
    if (is_struct_val(base) && !is_op("*")) {
        // struct name g; or struct name a[n];: in the data like an array (count the structs); g alone is the struct
        // (TY_SVAL), a the address of the first one
        int n = struct_of(base), s = new_sym(expect_name(), SK_ARRAY, line);
        syms[s].type = base;
        if (is_op("[")) {
            parse_array_size(s);
            syms[s].type = struct_ptr(n);
        } else syms[s].count = 1;
        return;
    }
    if (base == TY_PCHAR && !is_op("*") && tok_is(token + 1, "[")) {
        // char name[n]: n bytes; the name alone is a char * to the first one
        int s = new_sym(expect_name(), SK_ARRAY, line);
        syms[s].type = TY_PCHAR;
        parse_array_size(s);
        return;
    }
    int t = declarator_type(base), k = expect_name();
    if (is_op("(")) err_here("a function is declared alone: int f(int a);");
    int s = new_sym(k, SK_GLOBAL, line);
    syms[s].type = t;
    if (is_op("[")) {
        if (array_type(t) == 0) err_here("an array holds int, unsigned or char");
        syms[s].type = array_type(t);
        parse_array_size(s);
    } else if (is_op("=") && wide_type(t)) {
        token++;
        wide_global_value(s);
    } else if (is_op("=")) {
        token++;
        // a pointer: 0 (the null pointer of C), or an address with a cast to its type, as C wants it
        // (the registers of a board: unsigned *sio = (unsigned *)0xD0000000;)
        int cast = 0;
        if (t == TY_PCHAR && toks[token].kind == TK_STRING) {
            // char *msg = "hi": main puts the address of the string in
            values_sym = s;
            add_pointer_value(k, 0);
            return;
        }
        if (is_func_ptr(t) && toks[token].kind == TK_NAME) {
            // op f = add: main puts the address of the function in
            func_value_check(t);
            values_sym = s;
            add_pointer_value(k, 0);
            return;
        }
        if (is_pointer(t) && is_op("(") && type_start(token + 1)) {
            token++;
            if (parse_type(0) != t) fail_name(line, k, ": the cast names another type than the pointer");
            expect(")");
            cast = 1;
        }
        syms[s].value = const_expr();
        // a char, a short: its 8 or 16 bits (with zeros above them, as a store keeps them)
        if (small_size(t) == 1) syms[s].value = syms[s].value & 255;
        else if (small_size(t)) syms[s].value = syms[s].value & 0xFFFF;
        const char *form = ": a pointer of the top level starts with 0, an address cast to its type or no value";
        if (is_pointer(t) && !cast && syms[s].value != 0) fail_name(line, k, form);
    }
}

// a #pragma export (its token at) above something that is not a function
void export_misplaced(int at) {
    if (at >= 0) fail(toks[at].line, "#pragma export stands above a function of the DLL: int __stdcall add(int a, int b)");
}

void first_pass() {
    token = 0;
    int export_at = -1;     // the #pragma export above the next declaration, -1: none
    while (toks[token].kind != TK_EOF) {
        int line = toks[token].line;
        if (toks[token].kind == TK_EXPORT) {
            export_misplaced(export_at);
            export_at = token;
            token++;
        } else if (toks[token].kind == TK_PRAGMA) {
            export_misplaced(export_at);
            // the functions without a body from here on: of this DLL
            current_dll = token;
            if (is_kernel32(token)) current_dll = -1;
            current_cdecl = toks[token].value;
            // Linux: a shared library of it (libc.so.6, libm.so.6), each function cdecl
            if (libc_os()) {
                int n = toks[token].length;
                char *t = tok_text(token);
                if (n > 4 && same_chars(t + n - 4, ".dll", 4) && elf())
                    fail(line, "a DLL of Windows: on Linux the functions come from libc.so.6 (or another library: "
                               "#pragma import libm.so.6)");
                if (n > 4 && same_chars(t + n - 4, ".dll", 4))
                    fail(line, "a DLL of Windows: on macOS the functions come from the libSystem (or another library: "
                               "#pragma import /usr/lib/libz.dylib)");
                current_cdecl = 1;
            }
            token++;
        } else if (toks[token].kind == TK_AT) {
            // #pragma at <address>: the declaration below it, of a function without a body, declared here first
            export_misplaced(export_at);
            int at = token;
            token++;
            int start = token, t = parse_type(1), k = expect_name();
            if (!is_op("(")) fail(line, "#pragma at stands above the declaration of a function: void put_char(int c);");
            if (find_sym(k) >= 0) fail_name(toks[k].line, k, " is declared above without #pragma at");
            declare_function(start, t, k, toks[k].line);
            int s = find_sym(k);
            if (syms[s].body >= 0) fail_name(toks[k].line, k, " is at an address (#pragma at): it has no body");
            if (syms[s].varargs) fail_name(toks[k].line, k, ": ... not for a function at an address");
            int most_at = 4;                // Thumb: r0 .. r3; Xtensa: a10 .. a15; RISC-V: a0 .. a7
            if (xtensa()) most_at = 6;
            if (riscv()) most_at = 8;
            if (syms[s].param_count > most_at)
                fail_name(toks[k].line, k, " is at an address: 4 parameters at most (6 on the ESP32, 8 on RISC-V)");
            syms[s].kind = SK_AT;
            syms[s].value = toks[at].value;
        } else if (is_word("enum") || is_word("typedef") || (struct_word(token) && tok_is(token + 2, "{"))) {
            export_misplaced(export_at);
            if (is_word("enum")) parse_enum();
            else if (is_word("typedef")) parse_typedef();
            else parse_struct();
        } else {
            int start = token, base = parse_base(1);
            // a function: the type, its name, "(" (__stdcall between them: Windows calls it)
            int k = token;
            while (is_op_at(k, "*")) k++;
            if (tok_is(k, "__stdcall")) k++;
            if (tok_is(k + 1, "(")) {
                token = start;
                struct_value_ok = 1;
                int t = parse_type(1), cb = skip_stdcall();
                struct_value_ok = 0;
                if (is_struct_val(t)) struct_returns = 1;
                k = expect_name();
                int before = find_sym(k);
                declare_function(start, t, k, line);
                int f = find_sym(k);
                if (before >= 0 && syms[f].callback != cb) fail_name(line, k, " is declared in another way above");
                syms[f].callback = cb;
                if (export_at >= 0) syms[f].exported = 1;
                export_at = -1;
            } else {
                export_misplaced(export_at);
                if (base == TY_NONE && !is_op("(")) {
                    token = k + 1;
                    err_here("void is the type of a function without a value");
                }
                while (1) {
                    global_declarator(base, line);
                    if (!is_op(",")) break;
                    token++;
                }
                expect(";");
            }
        }
    }
    export_misplaced(export_at);
    // a function without a body is one of a DLL; ... there only with cdecl (C passes the arguments of ... so), in the
    // program with any function but one Windows calls
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_FUNC && syms[i].body < 0) syms[i].kind = SK_EXTERN;
        if (syms[i].exported && !make_dll)
            fail_name(syms[i].line, syms[i].name, ": #pragma export is for a DLL (#pragma dll above, or --dll)");
        if (syms[i].exported && syms[i].kind != SK_FUNC)
            fail_name(syms[i].line, syms[i].name, ": #pragma export stands above a function with a body");
        if (syms[i].exported && !syms[i].callback)
            fail_name(syms[i].line, syms[i].name, ": an exported function is __stdcall, as Windows and Delphi call it: "
                                                  "int __stdcall name(...)");
        if ((syms[i].kind != SK_FUNC || syms[i].callback || syms[i].varargs) && struct_value_of(i))
            fail_name(syms[i].line, syms[i].name, ": a struct as a parameter or value only of a function of the program "
                                                  "(with a body, without ...)");
        if (syms[i].callback && syms[i].kind == SK_EXTERN)
            fail_name(syms[i].line, syms[i].name, ": __stdcall is for a function with a body that Windows calls "
                                                  "(a function of a DLL is stdcall anyway)");
        if (syms[i].kind == SK_FUNC && syms[i].varargs && syms[i].callback)
            fail_name(syms[i].line, syms[i].name, ": __stdcall has no ... (Windows passes a fixed number)");
        if (syms[i].kind == SK_EXTERN && syms[i].varargs && wasm())
            fail_name(syms[i].line, syms[i].name, ": ... not for an import of WebAssembly (its type is fixed)");
        if (syms[i].kind == SK_EXTERN && syms[i].varargs && !syms[i].is_cdecl && !libc_os())
            fail_name(syms[i].line, syms[i].name, ": ... only with cdecl (#pragma import <file> cdecl)");
        // Windows has DLLs, a board has the functions of its console at their addresses
        if (syms[i].kind == SK_AT && !board())
            fail_name(syms[i].line, syms[i].name, " is at an address (#pragma at): only for a board (#pragma target)");
        if (syms[i].kind == SK_EXTERN && board())
            fail_name(syms[i].line, syms[i].name, " has no body: on a board a function of the console has #pragma at");
    }
}

// ========== CODE GENERATION: the back ends and the operations the parser calls ==========

// ---------- code buffer: bytes, labels, fixups, where code and data go ----------
// The code of the program goes into program_code. An address that is not known yet (a jump forward, a function,
// a global, a string, a function of the DLL) is a fixup: layout puts it in at the end. On x86 a jump/call fixup
// (FX_LABEL, FX_FUNC) is stored relative to the end of its own 4-byte field (rel32), all others are absolute
// addresses; on Thumb FX_B, FX_BL and FX_FUNC are the offsets of a b or a bl, FX_SYM and FX_STR words.

enum { IMAGE_BASE = 0x400000, CODE_RVA = 0x1000, FILE_ALIGN = 0x200, SECTION_ALIGN = 0x1000 };
// a DLL is meant for 0x10000000 (an exe, which loads it, sits at 0x400000; Windows moves it when its place is taken)
enum { DLL_BASE = 0x10000000 };

// the address the exe (or the DLL) is meant for: the addresses in its code start from it
int pe_base() {
    if (make_dll) return DLL_BASE;
    return IMAGE_BASE;
}
// a board: the program from the start of the RAM of the Pico (the code, then the data)
enum { PICO_RAM = 0x20000000 };
// the ESP32: the code from the start of its IRAM, the data in its DRAM; the ESP32-S3: one RAM on two buses, the code
// from 0x40378000 (the bus of the instructions), the data from 0x3FCA0000 (the bus of the data, behind the code)
enum { ESP32_IRAM = 0x40080000, ESP32_DRAM = 0x3FFB0000, S3_IRAM = 0x40378000, S3_DRAM = 0x3FCA0000 };

// where the code and the data of a program for the ESP32 or the ESP32-S3 go
int esp_iram() {
    if (target == TARGET_ESP32S3) return S3_IRAM;
    return ESP32_IRAM;
}
int esp_dram() {
    if (target == TARGET_ESP32S3) return S3_DRAM;
    return ESP32_DRAM;
}

// RISC-V: the room of the programs of the console, one piece for the code and the data behind it: the ESP32-C3 from
// 0x40380000 (160 KB less 16 KB for the stack), the ESP32-S31 from 0x2F000000 (232 KB less 16 KB)
int rv_base() {
    if (target == TARGET_ESP32S31) return 0x2F000000;
    return 0x40380000;
}
int rv_room() {
    if (target == TARGET_ESP32S31) return 0x36000;
    return 0x24000;
}
char *program_code = 0;
int code_length = 0;

// the labels of the code (by their number): their place in program_code
int *label_offset = 0, label_count = 0;

// the fixups: the place (offset) of an address of 4 bytes in the code, what it is (kind, FX_...), whose address
// (target)
enum {
    FX_LABEL = 0,   // label target (jmp, jz)
    FX_FUNC = 1,    // the function of symbol target (call)
    FX_SYM = 2,     // the variable of symbol target
    FX_STR = 3,     // string number target
    FX_EXT = 4,     // the address of the function of the DLL, symbol target (call [...])
    FX_EXIT = 5,    // the same for ExitProcess, which the program needs itself
    FX_B = 6,       // Thumb: b to label target (2 bytes)
    FX_BL = 7,      // Thumb: bl to label target (a routine behind the start: the division)
    FX_BSS = 8,     // a board: the address of the start (target 0) or the end (1) of the arrays, which the start of
                    // the program sets to 0 (they are not in the file)
    FX_BW = 9,      // Thumb-2 (Windows on ARM): b.w to label target (4 bytes, +-16 MB; the encoding of bl without bit
                    // 14 of its second halfword)
    FX_FADDR = 10,  // windows-x86: the address of the function of symbol target as a value (a __stdcall function;
                    // windows-x64: lea with FX_FUNC; windows-arm64: adrp and add; windows-arm: a word, + 1 for Thumb)
    FX_BASE = 11,   // ARM64 with based(): the start of the program (adrp and add into x28)
    FX_DEPTH = 12,  // WebAssembly: the depth of the br to the loop of the dispatch (target: the piece of the function
                    // the br stands in, less the ifs around it); put in at the end of the function
    FX_STACK = 13   // linux-x64, linux-arm64, macOS: the top of the own stack (lea rsp; adrp and add into x16)
};
struct fixup {
    int offset, kind, target;
};
struct fixup *fixups = 0;
int fixup_count = 0;

void emit_byte(int c) {
    program_code = ensure_room_byte(program_code, code_length);
    program_code[code_length] = c;
    code_length++;
}

// the bytes of hex text s, a fixed instruction: emit_hex_bytes("8B C8") is mov ecx, eax
void emit_hex_bytes(const char *s) {
    int i = 0;
    while (s[i] != 0) {
        if (s[i] == ' ') i++;
        else {
            emit_byte(hex_pair(s + i));
            i += 2;
        }
    }
}

// 4 bytes, the lowest first
void emit_u32(unsigned v) {
    for (int i = 0; i < 4; i++) {
        emit_byte((int)(v & 255));
        v >>= 8;
    }
}

// a fixup at the place the code has come to: layout puts in what it stands for (FX_...)
void add_fixup(int kind, int val) {
    fixups = (struct fixup *)ensure_room((char *)fixups, fixup_count, sizeof(struct fixup));
    fixups[fixup_count].offset = code_length;
    fixups[fixup_count].kind = kind;
    fixups[fixup_count].target = val;
    fixup_count++;
}

// an address of 4 bytes that layout puts in (FX_...)
void emit_fixup(int kind, int val) {
    add_fixup(kind, val);
    emit_u32(0);
}

// a new label: its number is its place in label_offset
int new_label() {
    label_offset = ensure_room_int(label_offset, label_count);
    label_offset[label_count] = -1;
    label_count++;
    return label_count - 1;
}

int label_last = -1;        // the place of the label put last (emit_jump_unless looks at it)

// WebAssembly: the labels put in the function so far (each one ends a block of the dispatch: the pieces of the
// function are counted from 0), and the number of the piece of each label (by the number of the label)
int wasm_pieces = 0, *wasm_label_piece = 0, wasm_label_room = 0;

void emit_label(int lab) {
    if (wasm()) {
        emit_byte(0x0B);            // end (of the block whose br goes here)
        wasm_pieces++;
        while (wasm_label_room <= lab) {
            wasm_label_piece = ensure_room_int(wasm_label_piece, wasm_label_room);
            wasm_label_room++;
        }
        wasm_label_piece[lab] = wasm_pieces;
    }
    label_offset[lab] = code_length;
    label_last = code_length;
}

// ---------- what the back ends share: the kinds of jumps, the conditions, wide values ----------
// The instructions the parser asks for, as bytes (with the instruction as a comment). The value of an expression is
// in eax; a value that waits for its operator is on the stack.

// the kinds of jumps the parser asks for: always, if the value is 0, if it is not
enum { JUMP = 0, JUMP_ZERO = 1, JUMP_NONZERO = 2 };

// the conditions of a comparison (signed: less, greater; unsigned: below, above): the second byte of set<cc> of x86,
// another target maps them to its own
enum {
    CC_BELOW = 0x92, CC_ABOVE_EQUAL = 0x93, CC_EQUAL = 0x94, CC_NOT_EQUAL = 0x95, CC_BELOW_EQUAL = 0x96,
    CC_ABOVE = 0x97, CC_LESS = 0x9C, CC_GREATER_EQUAL = 0x9D, CC_LESS_EQUAL = 0x9E, CC_GREATER = 0x9F
};

// the number written last by emit_number: where it starts and ends, its value (an operator takes it directly)
int number_start = -1, number_end = -1;
unsigned number_value = 0;

// the value is a long long: the operations of x64 get the prefix REX.W (48), those of A64 the bit sf; the parser sets
// it around the operations on such a value, else it is 0
int wide = 0;
// the arguments of the calls being read: 1 for one of 64 bits (call_func; from call_base on those of the call
// emit_call makes): x64_call, sysv_call and a64_call load it whole instead of widening an int with its sign
int *arg_wide = 0, call_base = 0;
// the same for a pointer (ARM64 with based(): a pointer to a function of the libc becomes an address)
int *arg_pointer = 0;

// the end of the comparison written last and its condition: a condition right behind it jumps by its flags. Thumb:
// where the comparison starts and its cmp too.
int compare_end = -1, compare_cc = 0, compare_mark = -1, compare_cmp = 0;

// ---------- back end Thumb: Pico, Pico 2, Linux ARM, Windows on ARM (32 bits) ----------
// The code the Cortex-M0+ of the RP2040 and the Cortex-M33 of the RP2350 both run: the
// value in r0 (eax of x86), r1 and r2 for a moment (ecx, edx), r3 for an offset, the stack in sp, the frame of a
// function in r7 (its locals from r7 + 0 up, then the saved r7 and lr, then the parameters), calls by bl. A number
// that does not fit into movs and every address is a word right in the code (ldr from the pc, a b over it). A jump
// is a b (+-2 KB: the code of one function); a conditional one a short branch over a b. Division and its rest: the
// routines udiv and sdiv behind the start (Thumb-1 has no division). A function of the console (#pragma at) is
// called as the Arm ABI calls: its arguments in r0 .. r3, blx.

int frame_slots = 0;        // the slots of the locals of the function being translated (its frame has that many)
int udiv_label = -1;        // the routines of the division (thumb_program_start)
int sdiv_label = -1;

// a halfword of the code, the lowest byte first
void thumb(int v) {
    emit_byte(v & 255);
    emit_byte((v >> 8) & 255);
}

// ldr reg, the word behind it: the number v, or (kind FX_SYM, FX_STR) the address of val that layout puts in. The pc
// reads from a multiple of 4: the word right behind the b, or one halfword further (the code starts at one).
void thumb_literal(int reg, int kind, int val, unsigned v) {
    if ((code_length & 2) == 0) {
        thumb(0x4800 + reg * 256);      // ldr reg, [pc, #0]
        thumb(0xE001);                  // b over the word
    } else {
        thumb(0x4801 + reg * 256);      // ldr reg, [pc, #4]
        thumb(0xE002);                  // b over the nop and the word
        thumb(0x46C0);                  // nop
    }
    if (kind >= 0) emit_fixup(kind, val);
    else emit_u32(v);
}

// a number into reg: movs (0 .. 255), movs and rsbs (-255 .. -1), else a word
void thumb_number_to(int reg, unsigned v) {
    int n = (int)v;
    if (n >= 0 && n <= 255) thumb(0x2000 + reg * 256 + n);         // movs reg, #n
    else if (n < 0 && n >= -255) {
        thumb(0x2000 + reg * 256 - n);                              // movs reg, #-n
        thumb(0x4240 + reg * 9);                                    // rsbs reg, reg, #0
    } else thumb_literal(reg, -1, 0, v);
}

// the place from r7 of a local (off -4, -8 ... of x86: r7 + 0, 4 ...) or a parameter (off 8, 12 ...: behind the
// locals, the saved r7 and lr)
int thumb_place(int off) {
    if (off < 0) return -off - 4;
    return off + 4 * frame_slots;
}

// ldr r0 (store: str r0) with the local or parameter at off
void thumb_frame_access(int store, int off) {
    int o = thumb_place(off);
    if (o <= 124) thumb(0x6800 - 0x800 * store + (o / 4) * 64 + 7 * 8);     // ldr / str r0, [r7, #o]
    else {
        thumb_number_to(3, (unsigned)o);                                    // r3 = o
        thumb(0x58F8 - 0x800 * store);                                      // ldr / str r0, [r7, r3]
    }
}

// bl to label lab (a routine behind the start)
void thumb_bl(int lab) {
    add_fixup(FX_BL, lab);
    thumb(0xF000);
    thumb(0xF800);
}

// The jumps in a function: a b to label lab (layout puts in its offset), +-2 KB. On Linux on ARM a bl (+-4 MB, the
// functions of a program there can be longer; the frame keeps lr, so the bl may change it: Thumb-1 of the Pi Zero has
// no longer b), on Windows on ARM (always Thumb-2) a b.w: a debugger takes it for a jump, not for a call. b_over:
// what a branch over the jump adds to its offset (0 over a b, 1 over a bl or b.w).
void thumb_b(int lab) {
    if (windows_arm()) {
        add_fixup(FX_BW, lab);
        thumb(0xF000);
        thumb(0xB800);
    } else if (elf_arm()) thumb_bl(lab);
    else {
        add_fixup(FX_B, lab);
        thumb(0xE000);
    }
}

int b_over() {
    return arm32_os() ? 1 : 0;
}

// a jump of kind k: always a b; if r0 is 0 (or is not) a short branch over the b
void thumb_jump(int k, int lab) {
    if (k != JUMP) {
        thumb(0x2800);                                  // cmp r0, #0
        if (k == JUMP_ZERO) thumb(0xD100 + b_over());   // bne over the b
        else thumb(0xD000 + b_over());                  // beq over the b
    }
    thumb_b(lab);
}

// the branch of condition cc over the next halfword: b<cond> with offset 0
int thumb_branch(int cc) {
    if (cc == CC_EQUAL) return 0xD000;          // beq
    if (cc == CC_NOT_EQUAL) return 0xD100;      // bne
    if (cc == CC_ABOVE_EQUAL) return 0xD200;    // bhs
    if (cc == CC_BELOW) return 0xD300;          // blo
    if (cc == CC_ABOVE) return 0xD800;          // bhi
    if (cc == CC_BELOW_EQUAL) return 0xD900;    // bls
    if (cc == CC_GREATER_EQUAL) return 0xDA00;  // bge
    if (cc == CC_LESS) return 0xDB00;           // blt
    if (cc == CC_GREATER) return 0xDC00;        // bgt
    return 0xDD00;                              // ble
}

// cmp (r0 with r1, or with a number) and 1 or 0 into r0 by condition cc: a branch over the 0 when it holds (the movs
// of the 1 comes first: a movs sets the flags)
void thumb_compare(int cc, int cmp) {
    compare_mark = code_length;
    thumb(0x2201);                  // movs r2, #1
    thumb(cmp);                     // cmp r0, r1 / cmp r0, #n
    thumb(thumb_branch(cc));        // b<cc> over the next
    thumb(0x2200);                  // movs r2, #0
    thumb(0x0010);                  // movs r0, r2
    compare_end = code_length;
    compare_cc = cc;
    compare_cmp = cmp;
}

// The condition just read (its value in r0): a jump to label lab if it is 0. A comparison right before it (no other
// code, no label in it) is taken back to its cmp: b<cc> over a b.
void thumb_jump_unless(int lab) {
    if (compare_end == code_length && label_last <= compare_mark) {
        code_length = compare_mark;
        thumb(compare_cmp);
        thumb(thumb_branch(compare_cc) + b_over());
        thumb_b(lab);
    } else thumb_jump(JUMP_ZERO, lab);
    compare_end = -1;
}

// the division of r0 by r1 (bl udiv, sdiv): the quotient in r0, the rest in r1
void thumb_divide(int sign) {
    if (sign) thumb_bl(sdiv_label);
    else thumb_bl(udiv_label);
}

// r0 <c> r1 into r0 for the operator character c: + - * / % & | ^, < for <<, > for >> (sign: of signed numbers)
void thumb_operator(int c, int sign) {
    switch (c) {
    case '+': thumb(0x1840); break;             // adds r0, r0, r1
    case '-': thumb(0x1A40); break;             // subs r0, r0, r1
    case '*': thumb(0x4348); break;             // muls r0, r1, r0
    case '/': thumb_divide(sign); break;
    case '%':
        thumb_divide(sign);
        thumb(0x0008);                          // movs r0, r1 (the rest)
        break;
    case '&': thumb(0x4008); break;             // ands r0, r1
    case '|': thumb(0x4308); break;             // orrs r0, r1
    case '^': thumb(0x4048); break;             // eors r0, r1
    default:
        thumb(0x221F);                          // movs r2, #31
        thumb(0x4011);                          // ands r1, r2 (the count modulo 32, as x86 takes it)
        if (c == '<') thumb(0x4088);            // lsls r0, r1
        else if (sign) thumb(0x4108);           // asrs r0, r1
        else thumb(0x40C8);                     // lsrs r0, r1
    }
}

// r0 <c> v for a number v on the right: << >> and + - of a byte directly, else v into r1 and thumb_operator
void thumb_operator_number(int c, int sign, unsigned v) {
    int n = (int)v;
    if (c == '<' || c == '>') {
        n = n & 31;
        if (n == 0) return;
        if (c == '<') thumb(n * 64);                // lsls r0, r0, #n
        else if (sign) thumb(0x1000 + n * 64);      // asrs r0, r0, #n
        else thumb(0x0800 + n * 64);                // lsrs r0, r0, #n
    } else if (c == '+' && n >= 0 && n <= 255) thumb(0x3000 + n);       // adds r0, #n
    else if (c == '-' && n >= 0 && n <= 255) thumb(0x3800 + n);         // subs r0, #n
    else {
        thumb_number_to(1, v);
        thumb_operator(c, sign);
    }
}

// r0 / v or r0 % v (c) for a number v (power: 2^k, as emit_divide_number finds it): unsigned a shift and an and,
// signed the same after a bias of 2^k - 1 for a negative r0 (r2); another number into r1, then the division
void thumb_divide_number(int c, int sign, unsigned v, int k, int power) {
    if (power && k == 0) {
        if (c == '%') thumb(0x2000);                // x % 1: movs r0, #0 (x / 1: nothing)
    } else if (power && !sign) {
        if (c == '/') thumb(0x0800 + k * 64);       // lsrs r0, r0, #k
        else thumb_operator_number('&', 0, v - 1);
    } else if (power) {
        thumb(0x17C2);                              // asrs r2, r0, #31
        thumb(0x0812 + (32 - k) * 64);              // lsrs r2, r2, #32 - k
        thumb(0x1880);                              // adds r0, r0, r2
        if (c == '/') thumb(0x1000 + k * 64);       // asrs r0, r0, #k
        else {
            thumb_operator_number('&', 0, v - 1);   // r1 = 2^k - 1; ands r0, r1
            thumb(0x1A80);                          // subs r0, r0, r2
        }
    } else {
        thumb_number_to(1, v);
        thumb_operator(c, sign);
    }
}

// sp up (sub 0: add) or down (sub 1) by n bytes, a multiple of 4: 508 at most at once
void thumb_move_sp(int sub, int n) {
    while (n > 0) {
        int b = n;
        if (b > 508) b = 508;
        thumb(0xB000 + 0x80 * sub + b / 4);     // add / sub sp, #b
        n -= b;
    }
}

// An element behind a pointer: the pointer is on the stack, the index in r0; size an access_size (1 a char, 2 and 3
// an unsigned short and a short, 4 an int)
void thumb_element_load(int size) {
    thumb(0xBC02);                              // pop {r1} (the pointer)
    if (size == 1) thumb(0x5C08);               // ldrb r0, [r1, r0]
    else if (size == 2 || size == 3) {
        thumb(0x0040);                          // lsls r0, r0, #1
        if (size == 2) thumb(0x5A08);           // ldrh r0, [r1, r0]
        else thumb(0x5E08);                     // ldrsh r0, [r1, r0]
    } else {
        thumb(0x0080);                          // lsls r0, r0, #2
        thumb(0x5808);                          // ldr r0, [r1, r0]
    }
}

// p[i] += e: [sp] = the index, [sp + 4] = the pointer (they stay); the element into r0
void thumb_element_peek(int size) {
    thumb(0x9900);                              // ldr r1, [sp, #0]
    thumb(0x9A01);                              // ldr r2, [sp, #4]
    if (size == 1) thumb(0x5C50);               // ldrb r0, [r2, r1]
    else if (size == 2 || size == 3) {
        thumb(0x004B);                          // lsls r3, r1, #1
        if (size == 2) thumb(0x5AD0);           // ldrh r0, [r2, r3]
        else thumb(0x5ED0);                     // ldrsh r0, [r2, r3]
    } else {
        thumb(0x008B);                          // lsls r3, r1, #2
        thumb(0x58D0);                          // ldr r0, [r2, r3]
    }
}

// p[i] = e: the value in r0 into the element; the index and the pointer from the stack
void thumb_element_store(int size) {
    thumb(0xBC06);                              // pop {r1, r2} (the index, the pointer)
    if (size == 1) thumb(0x5450);               // strb r0, [r2, r1]
    else if (size == 2 || size == 3) {
        thumb(0x0049);                          // lsls r1, r1, #1
        thumb(0x5250);                          // strh r0, [r2, r1]
    } else {
        thumb(0x0089);                          // lsls r1, r1, #2
        thumb(0x5050);                          // str r0, [r2, r1]
    }
}

// Linux and Windows on ARM: a call of function s of the libc or a DLL, its n arguments on the stack (the first one
// deepest), as the Arm ABI wants it (Windows on ARM calls the same way, stdcall and cdecl alike): the first four in
// r0 .. r3, the others from sp up, sp a multiple of 8 at the call. r5 keeps sp (the function gives r4 .. r11 back
// unchanged; the code of cBelle uses r5 and r6 nowhere else), r6 for a moment; the address of s from its slot (the
// dynamic loader put it there) into r4, blx (it may be Thumb or ARM code); then sp back and the arguments off; the
// value in r0.
void thumb_libc_call(int s, int n) {
    if (n > 32) fail_name(toks[token].line, syms[s].name, ": 32 arguments at most for a function of the libc on ARM");
    thumb(0x466D);                              // mov r5, sp
    if (n > 4) thumb_move_sp(1, 4 * (n - 4));
    thumb(0x466E);                              // mov r6, sp
    thumb(0x08F6);                              // lsrs r6, r6, #3
    thumb(0x00F6);                              // lsls r6, r6, #3
    thumb(0x46B5);                              // mov sp, r6
    for (int i = 4; i < n; i++) {
        thumb(0x682E + ((n - 1 - i) << 6));     // ldr r6, [r5, #4 * (n - 1 - i)]
        thumb(0x9600 + (i - 4));                // str r6, [sp, #4 * (i - 4)]
    }
    for (int i = 0; i < n && i < 4; i++) thumb(0x6828 + ((n - 1 - i) << 6) + i);  // ldr r<i>, [r5, #4 * (n - 1 - i)]
    thumb_literal(4, FX_EXT, s, 0);             // r4 = the slot of s
    thumb(0x6824);                              // ldr r4, [r4]
    thumb(0x47A0);                              // blx r4
    thumb(0x46AD);                              // mov sp, r5
}

// a call of function s, its n arguments on the stack (the first one deepest); its value in r0. A function of the
// console (#pragma at): its arguments into r0 .. r3, its address (with the bit of Thumb) into r4, blx (r4 is kept
// by the start of the program and by the console). A function of the libc or a DLL: thumb_libc_call.
void thumb_call(int s, int n) {
    if (syms[s].kind == SK_EXTERN) thumb_libc_call(s, n);
    else if (syms[s].kind == SK_AT) {
        for (int i = 0; i < n; i++) thumb(0x9800 + i * 256 + (n - 1 - i));   // ldr r<i>, [sp, #4 * (n - 1 - i)]
        thumb_literal(4, -1, 0, (unsigned)syms[s].value | 1);
        thumb(0x47A0);                          // blx r4
    } else {
        add_fixup(FX_FUNC, s);
        thumb(0xF000);                          // bl function
        thumb(0xF800);
    }
    thumb_move_sp(0, 4 * n);
}

// the frame: r7 and lr onto the stack, sp below the most locals of the function, r7 = sp
void thumb_frame(int most) {
    frame_slots = most;
    thumb(0xB580);                              // push {r7, lr}
    thumb_move_sp(1, 4 * most);
    thumb(0x466F);                              // mov r7, sp
}

// a function Windows calls (__stdcall, windows-arm): r0 .. r3 pushed at its entry, r5 in its first slot
int thumb_callback = 0;

// return: sp behind the locals, r7 and the pc back; a function Windows calls: r5 back from its slot, the four words of
// r0 .. r3 off the stack, back by bx
void thumb_epilogue() {
    if (thumb_callback) {
        thumb(0x683D);                          // ldr r5, [r7, #0]
        thumb(0x46BD);                          // mov sp, r7
        thumb_move_sp(0, 4 * frame_slots);
        thumb(0xBC80);                          // pop {r7}
        thumb(0xBC08);                          // pop {r3}: the return address
        thumb(0xB004);                          // add sp, #16: r0 .. r3
        thumb(0x4718);                          // bx r3
        return;
    }
    thumb(0x46BD);                              // mov sp, r7
    thumb_move_sp(0, 4 * frame_slots);
    thumb(0xBD80);                              // pop {r7, pc}
}

// The start of the program (at 0x20000000): the console (and the debugger) calls it as a function, r0 the text of
// the arguments: r4 .. r7 and lr onto the stack, main, then back with its value as the code (void main: 0; the
// console says "Program ended (code n)"; exit(n) of the console ends it from any depth). Behind it the routines of
// the division:
//   udiv: r0 / r1 unsigned: the quotient in r0, the rest in r1 (32 steps of shift and subtract; a carry out of the
//         rest means it is larger than r1); r2, r3 change
//   sdiv: the same signed (towards 0, the rest with the sign of r0, as C): the amounts by udiv, the signs after
void thumb_division();

void thumb_program_start(int m, int no_value) {
    if (elf_arm()) {
        // Linux on ARM: the entry point is ARM code (the dynamic loader jumps to it as it is), into Thumb at once;
        // the arrays are 0 already (the ELF has them as memory without bytes in the file). main, then exit of the
        // libc with its value (sp is a multiple of 8, as Linux started the program)
        emit_hex_bytes("01 C0 8F E2 1C FF 2F E1");  // add ip, pc, #1; bx ip (to the Thumb code behind it)
        add_fixup(FX_FUNC, m);
        thumb(0xF000);              // bl main
        thumb(0xF800);
        if (no_value) thumb(0x2000);    // movs r0, #0
        thumb_literal(4, FX_EXIT, 0, 0);    // r4 = the slot of exit
        thumb(0x6824);              // ldr r4, [r4]
        thumb(0x47A0);              // blx r4
    } else if (windows_arm()) {
        // Windows on ARM: the entry point is Thumb code already (bit 0 of its address in the header), sp a multiple of
        // 8, the arrays 0 (memory of .data behind its bytes in the file): main, then ExitProcess with its value
        add_fixup(FX_FUNC, m);
        thumb(0xF000);              // bl main
        thumb(0xF800);
        if (no_value) thumb(0x2000);    // movs r0, #0
        thumb_literal(4, FX_EXIT, 0, 0);    // r4 = the slot of ExitProcess
        thumb(0x6824);              // ldr r4, [r4]
        thumb(0x47A0);              // blx r4
    } else {
        thumb(0xB5F0);              // push {r4, r5, r6, r7, lr}
        // the arrays to 0 (they are not in the file: layout_pico), r0 (the arguments) kept
        emit_hex_bytes("03 49 03 4A 00 23");    // ldr r1, from; ldr r2, to; movs r3, #0
        emit_hex_bytes("91 42 05 D2 08 C1 FB E7");  // cmp r1, r2; bhs over the words; stm r1!, {r3}; b to the cmp
        emit_fixup(FX_BSS, 0);      // from: the start of the arrays
        emit_fixup(FX_BSS, 1);      // to: their end
        add_fixup(FX_FUNC, m);
        thumb(0xF000);              // bl main
        thumb(0xF800);
        if (no_value) thumb(0x2000);    // movs r0, #0
        thumb(0xBDF0);              // pop {r4, r5, r6, r7, pc}
    }
    thumb_division();
}

// the routines of the division (udiv, sdiv: thumb_program_start), behind the start of the program or the entry of a
// DLL
void thumb_division() {
    udiv_label = new_label();
    sdiv_label = new_label();
    emit_label(udiv_label);
    thumb(0x2200);                  // movs r2, #0 (the rest)
    thumb(0x2320);                  // movs r3, #32
    thumb(0x0040);                  // lsls r0, r0, #1 (the next bit of r0 into C, a 0 in for the quotient)
    thumb(0x4152);                  // adcs r2, r2
    thumb(0xD201);                  // bcs to the subs (the rest has 33 bits: larger than r1)
    thumb(0x428A);                  // cmp r2, r1
    thumb(0xD301);                  // blo over the subs and the adds
    thumb(0x1A52);                  // subs r2, r2, r1
    thumb(0x3001);                  // adds r0, #1 (the bit of the quotient)
    thumb(0x3B01);                  // subs r3, #1
    thumb(0xD1F6);                  // bne to the lsls
    thumb(0x0011);                  // movs r1, r2
    thumb(0x4770);                  // bx lr
    emit_label(sdiv_label);
    thumb(0xB510);                  // push {r4, lr}
    thumb(0x2400);                  // movs r4, #0 (bit 0: the quotient negative, bit 1: the rest)
    thumb(0x2800);                  // cmp r0, #0
    thumb(0xDA01);                  // bge over the next two
    thumb(0x4240);                  // rsbs r0, r0, #0
    thumb(0x2403);                  // movs r4, #3
    thumb(0x2900);                  // cmp r1, #0
    thumb(0xDA02);                  // bge over the next three
    thumb(0x4249);                  // rsbs r1, r1, #0
    thumb(0x2201);                  // movs r2, #1
    thumb(0x4054);                  // eors r4, r2
    thumb_bl(udiv_label);           // bl udiv
    thumb(0x07E2);                  // lsls r2, r4, #31 (bit 0 into N)
    thumb(0xD500);                  // bpl over the next
    thumb(0x4240);                  // rsbs r0, r0, #0
    thumb(0x07A2);                  // lsls r2, r4, #30 (bit 1 into N)
    thumb(0xD500);                  // bpl over the next
    thumb(0x4249);                  // rsbs r1, r1, #0
    thumb(0xBD10);                  // pop {r4, pc}
}

// ---------- back end Xtensa: ESP32, ESP32-S3 (its LX7 runs the same code) ----------
// The code of the Xtensa LX6, the same as abelle_esp32 makes: the value in a2 (eax of x86), a3 and a4 for a moment,
// the stack in a1, the frame of a function in a15 (its locals from a15 + 0 up, then the saved a15 and a0, then the
// parameters), calls by call0 (the return address in a0; no register windows; a function starts at a multiple of
// 4). A number that does not fit into movi and every address is a literal in front of its function (l32r): the
// literals of a function are collected while it is made and go in front of it at its end (xtensa_function_end).
// A conditional jump is a short branch over a j (+-128 KB). A function of the console (#pragma at) is called
// windowed, as the console calls (callx8, its arguments in a10 .. a15). The division: quos, quou, rems, remu.

// the literals of the function being made: the number, or (kind FX_SYM, FX_STR) the symbol or string whose address
// it is (layout puts it in); the place of each l32r in the code, and the index of its literal
struct lit {
    int word, kind;
};
struct lit_use {
    int at, index;
};
struct lit *lits = 0;
int lit_count = 0;
struct lit_use *lit_uses = 0;
int lit_use_count = 0;

// l32r reg, a literal: the number v, or the address of val (kind FX_SYM, FX_STR); its offset comes at the end of the
// function. The same literal once.
void xtensa_literal(int reg, int kind, int val, unsigned v) {
    int w = (int)v;
    if (kind >= 0) w = val;
    int k = -1;
    for (int i = 0; i < lit_count; i++) {
        if (lits[i].kind == kind && lits[i].word == w) k = i;
    }
    if (k < 0) {
        lits = (struct lit *)ensure_room((char *)lits, lit_count, sizeof(struct lit));
        lits[lit_count].word = w;
        lits[lit_count].kind = kind;
        k = lit_count;
        lit_count++;
    }
    lit_uses = (struct lit_use *)ensure_room((char *)lit_uses, lit_use_count, sizeof(struct lit_use));
    lit_uses[lit_use_count].at = code_length;
    lit_uses[lit_use_count].index = k;
    lit_use_count++;
    emit_byte(reg * 16 + 1);        // l32r reg, literal
    emit_byte(0);
    emit_byte(0);
}

// The code from place to on taken back (a push and a number before an operator that takes the number itself): on
// the ESP32 also the l32r in it (their offsets would go into other code at the end of the function)
void take_back(int to) {
    code_length = to;
    while (lit_use_count > 0 && lit_uses[lit_use_count - 1].at >= to) lit_use_count--;
}

// a number into reg: movi.n (-32 .. 95), movi (-2048 .. 2047), else a literal
void xtensa_number_to(int reg, unsigned v) {
    int n = (int)v;
    if (n >= -32 && n <= 95) {
        emit_byte(((n >> 4) & 7) * 16 + 0x0C);     // movi.n reg, n
        emit_byte((n & 15) * 16 + reg);
    } else if (n >= -2048 && n <= 2047) {
        emit_byte(reg * 16 + 2);                    // movi reg, n
        emit_byte(0xA0 + ((n >> 8) & 15));
        emit_byte(n & 255);
    } else xtensa_literal(reg, -1, 0, v);
}

// l32i (store: s32i) a2 with the local or parameter at off (its place from a15 as on Thumb from r7)
void xtensa_frame_access(int store, int off) {
    int o = thumb_place(off);
    if (o <= 60) {
        emit_byte(0x28 + store);                    // l32i.n / s32i.n a2, a15, o
        emit_byte((o / 4) * 16 + 15);
    } else if (o <= 1020) {
        emit_byte(0x22);                            // l32i / s32i a2, a15, o
        emit_byte(0x2F + 0x40 * store);
        emit_byte(o / 4);
    } else {
        xtensa_number_to(3, (unsigned)o);
        emit_hex_bytes("FA 33");                    // add.n a3, a3, a15
        emit_byte(0x28 + store);                    // l32i.n / s32i.n a2, a3, 0
        emit_byte(0x03);
    }
}

// j to label lab (layout puts in its offset)
void xtensa_j(int lab) {
    add_fixup(FX_B, lab);
    emit_hex_bytes("06 00 00");                     // j lab
}

// a jump of kind k: always a j; if a2 is 0 (or is not) a short branch over the j
void xtensa_jump(int k, int lab) {
    if (k == JUMP_ZERO) emit_hex_bytes("56 22 00");         // bnez a2, over the j
    else if (k == JUMP_NONZERO) emit_hex_bytes("16 22 00"); // beqz a2, over the j
    xtensa_j(lab);
}

// the branch of condition cc between a2 (left) and a3 (right), 3 bytes, over the next 2 bytes (its last byte: the
// offset)
int xtensa_branch(int cc) {
    if (cc == CC_EQUAL) return 0x011237;            // beq a2, a3
    if (cc == CC_NOT_EQUAL) return 0x019237;        // bne a2, a3
    if (cc == CC_LESS) return 0x012237;             // blt a2, a3
    if (cc == CC_GREATER_EQUAL) return 0x01A237;    // bge a2, a3
    if (cc == CC_LESS_EQUAL) return 0x01A327;       // bge a3, a2
    if (cc == CC_GREATER) return 0x012327;          // blt a3, a2
    if (cc == CC_BELOW) return 0x013237;            // bltu a2, a3
    if (cc == CC_ABOVE_EQUAL) return 0x01B237;      // bgeu a2, a3
    if (cc == CC_BELOW_EQUAL) return 0x01B327;      // bgeu a3, a2
    return 0x013327;                                // bltu a3, a2 (above)
}

void xtensa_emit24(int v) {
    emit_byte(v & 255);
    emit_byte((v >> 8) & 255);
    emit_byte((v >> 16) & 255);
}

// 1 or 0 into a2 by condition cc of a2 and a3: a branch over the 0 when it holds
void xtensa_compare(int cc) {
    compare_mark = code_length;
    emit_hex_bytes("0C 14");                        // movi.n a4, 1
    xtensa_emit24(xtensa_branch(cc));               // b<cc> over the next
    emit_hex_bytes("0C 04 2D 04");                  // movi.n a4, 0; mov.n a2, a4
    compare_end = code_length;
    compare_cc = cc;
}

// The condition just read: a jump to label lab if it is 0. A comparison right before it (no other code, no label in
// it) is taken back to its branch: b<cc> over a j.
void xtensa_jump_unless(int lab) {
    if (compare_end == code_length && label_last <= compare_mark) {
        code_length = compare_mark;
        xtensa_emit24((xtensa_branch(compare_cc) & 0xFFFF) | 0x020000);     // b<cc> over the j
        xtensa_j(lab);
    } else xtensa_jump(JUMP_ZERO, lab);
    compare_end = -1;
}

// a2 <c> a3 into a2 for the operator character c: + - * / % & | ^, < for <<, > for >> (sign: of signed numbers)
void xtensa_operator(int c, int sign) {
    switch (c) {
    case '+': emit_hex_bytes("3A 22"); break;                   // add.n a2, a2, a3
    case '-': emit_hex_bytes("30 22 C0"); break;                // sub a2, a2, a3
    case '*': emit_hex_bytes("30 22 82"); break;                // mull a2, a2, a3
    case '/':
        if (sign) emit_hex_bytes("30 22 D2");                   // quos a2, a2, a3
        else emit_hex_bytes("30 22 C2");                        // quou a2, a2, a3
        break;
    case '%':
        if (sign) emit_hex_bytes("30 22 F2");                   // rems a2, a2, a3
        else emit_hex_bytes("30 22 E2");                        // remu a2, a2, a3
        break;
    case '&': emit_hex_bytes("30 22 10"); break;                // and a2, a2, a3
    case '|': emit_hex_bytes("30 22 20"); break;                // or a2, a2, a3
    case '^': emit_hex_bytes("30 22 30"); break;                // xor a2, a2, a3
    case '<': emit_hex_bytes("00 13 40 00 22 A1"); break;       // ssl a3; sll a2, a2 (the count modulo 32)
    default:
        if (sign) emit_hex_bytes("00 03 40 20 20 B1");          // ssr a3; sra a2, a2
        else emit_hex_bytes("00 03 40 20 20 91");               // ssr a3; srl a2, a2
    }
}

// a2 <c> v for a number v: + and - of -128 .. 127 by addi, else v into a3 and xtensa_operator
void xtensa_operator_number(int c, int sign, unsigned v) {
    int n = (int)v;
    if (c == '-') n = -n;
    if ((c == '+' || c == '-') && n >= -128 && n <= 127) {
        emit_hex_bytes("22 C2");                    // addi a2, a2, n
        emit_byte(n & 255);
        return;
    }
    xtensa_number_to(3, v);
    xtensa_operator(c, sign);
}

// sp up (sub 0) or down (sub 1) by n bytes, a multiple of 4: addi.n for up to 15, addi for up to 124 (-128) at once
void xtensa_move_sp(int sub, int n) {
    while (n > 0) {
        int b = n;
        if (sub) {
            if (b > 128) b = 128;
            emit_hex_bytes("12 C1");                // addi a1, a1, -b
            emit_byte(256 - b);
        } else if (b <= 15) {
            emit_byte(b * 16 + 0x0B);               // addi.n a1, a1, b
            emit_byte(0x11);
        } else {
            if (b > 124) b = 124;
            emit_hex_bytes("12 C1");                // addi a1, a1, b
            emit_byte(b);
        }
        n -= b;
    }
}

// An element behind a pointer: the pointer is on the stack, the index in a2; size an access_size (1 a char, 2 and 3
// an unsigned short and a short, 4 an int)
void xtensa_element_load(int size) {
    emit_hex_bytes("38 01 4B 11");                  // l32i.n a3, a1, 0; addi.n a1, a1, 4 (the pointer)
    if (size == 1) emit_hex_bytes("2A 33 22 03 00");    // add.n a3, a3, a2; l8ui a2, a3, 0
    else if (size == 2) emit_hex_bytes("30 32 90 22 13 00");    // addx2 a3, a2, a3; l16ui a2, a3, 0
    else if (size == 3) emit_hex_bytes("30 32 90 22 93 00");    // addx2 a3, a2, a3; l16si a2, a3, 0
    else emit_hex_bytes("30 32 A0 28 03");              // addx4 a3, a2, a3; l32i.n a2, a3, 0
}

// p[i] += e: [a1] = the index, [a1 + 4] = the pointer (they stay); the element into a2
void xtensa_element_peek(int size) {
    emit_hex_bytes("38 01 48 11");                  // l32i.n a3, a1, 0; l32i.n a4, a1, 4
    if (size == 1) emit_hex_bytes("3A 44 22 04 00");    // add.n a4, a4, a3; l8ui a2, a4, 0
    else if (size == 2) emit_hex_bytes("40 43 90 22 14 00");    // addx2 a4, a3, a4; l16ui a2, a4, 0
    else if (size == 3) emit_hex_bytes("40 43 90 22 94 00");    // addx2 a4, a3, a4; l16si a2, a4, 0
    else emit_hex_bytes("40 43 A0 28 04");              // addx4 a4, a3, a4; l32i.n a2, a4, 0
}

// p[i] = e: the value in a2 into the element; the index and the pointer from the stack
void xtensa_element_store(int size) {
    emit_hex_bytes("38 01 48 11 8B 11");            // l32i.n a3, a1, 0; l32i.n a4, a1, 4; addi.n a1, a1, 8
    if (size == 1) emit_hex_bytes("3A 44 22 44 00");    // add.n a4, a4, a3; s8i a2, a4, 0
    else if (size == 2 || size == 3) emit_hex_bytes("40 43 90 22 54 00");  // addx2 a4, a3, a4; s16i a2, a4, 0
    else emit_hex_bytes("40 43 A0 29 04");              // addx4 a4, a3, a4; s32i.n a2, a4, 0
}

// A call of function s, its n arguments on the stack (the first one deepest); its value in a2. A function of the
// console (#pragma at) windowed, as the console calls: callx8, the arguments in a10 .. a15, its value in a10. The
// callee takes a8 .. a15 (its a0 .. a7), so a15 waits in a7 and a1 in a6 (a4 .. a7 come back as they were: the
// register windows keep them); a1 down to a multiple of 16 for it. When the callee needs more registers, the
// processor puts a4 .. a7 of this frame below the stack pointer of the frame before it, which it reads at a1 - 12:
// the call puts there an a1 of its own, whose place for a4 .. a7 is the 16 bytes at a1 (32 bytes of the stack).
void xtensa_call(int s, int n) {
    if (syms[s].kind == SK_AT) {
        emit_hex_bytes("7D 0F 6D 01");              // mov.n a7, a15; mov.n a6, a1
        for (int i = 0; i < n; i++) {
            emit_byte((10 + i) * 16 + 8);           // l32i.n a10 + i, a1, 4 * (n - 1 - i)
            emit_byte((n - 1 - i) * 16 + 1);
        }
        emit_hex_bytes("7C 05 50 11 10");           // movi.n a5, -16; and a1, a1, a5
        emit_hex_bytes("12 C1 E0 52 C1 20");        // addi a1, a1, -32; addi a5, a1, 32
        emit_hex_bytes("82 C1 F0 59 18");           // addi a8, a1, -16; s32i.n a5, a8, 4 (the word at a1 - 12)
        xtensa_literal(8, -1, 0, (unsigned)syms[s].value);
        emit_hex_bytes("E0 08 00");                 // callx8 a8
        emit_hex_bytes("1D 06 FD 07 2D 0A");        // mov.n a1, a6; mov.n a15, a7; mov.n a2, a10
    } else {
        add_fixup(FX_FUNC, s);
        emit_hex_bytes("05 00 00");                 // call0 function
    }
    xtensa_move_sp(0, 4 * n);
}

// the frame: a0 and a15 onto the stack, a1 below the most locals of the function, a15 = a1
void xtensa_frame(int most) {
    frame_slots = most;
    lit_count = 0;
    lit_use_count = 0;
    emit_hex_bytes("12 C1 F8 09 11 F9 01");         // addi a1, a1, -8; s32i.n a0, a1, 4; s32i.n a15, a1, 0
    xtensa_move_sp(1, 4 * most);
    emit_hex_bytes("FD 01");                        // mov.n a15, a1
}

// return: a1 behind the locals, a15 and a0 back
void xtensa_epilogue() {
    emit_hex_bytes("1D 0F");                        // mov.n a1, a15
    xtensa_move_sp(0, 4 * frame_slots);
    emit_hex_bytes("F8 01 08 11 8B 11");            // l32i.n a15, a1, 0; l32i.n a0, a1, 4; addi.n a1, a1, 8
    emit_hex_bytes("0D F0");                        // ret.n
}

// The start of the program (at the start of the IRAM): the console (and the debugger) calls it by callx8: its own
// window, a0 kept in its frame over call0 main, then back with retw when main ends, with its value as the code
// (void main: 0; the console says "Program ended (code n)"); exit(n) of the console ends it from any depth.
// A frame of 48 bytes: when main calls a function at an address (callx8) and the processor needs the registers, it
// puts the frame of the caller (the console) away first, then this one, whose a4 .. a7 go 32 bytes below the sp of
// the caller: 16 bytes above this sp, not on the a0 here. retw takes the frame of the caller back from below the a1
// here: there first an sp that is valid (this one).
void xtensa_program_start(int m, int no_value) {
    emit_hex_bytes("36 61 00");                     // entry a1, 48
    // the arrays to 0 (they are not in the file: layout_esp32), a2 (the arguments) kept: j over two words (at 8 and
    // 12), l32r a8 and a9 of them, then a word of 0 after the other while a8 < a9
    emit_hex_bytes("46 02 00 00 00");               // j to the l32r; two bytes to the words
    emit_fixup(FX_BSS, 0);                          // the start of the arrays
    emit_fixup(FX_BSS, 1);                          // their end
    emit_hex_bytes("81 FE FF 91 FE FF 0C 0A");      // l32r a8, the start; l32r a9, the end; movi.n a10, 0
    emit_hex_bytes("97 B8 06 A9 08 4B 88 46 FD FF");    // bgeu a8, a9, over; s32i.n a10, a8, 0; addi.n a8, a8, 4; j
    emit_hex_bytes("02 61 00");                     // s32i a0, a1, 0
    add_fixup(FX_FUNC, m);
    emit_hex_bytes("05 00 00");                     // call0 main
    emit_hex_bytes("02 21 00");                     // l32i a0, a1, 0
    emit_hex_bytes("82 C1 F0 19 18");               // addi a8, a1, -16; s32i.n a1, a8, 4 (the word at a1 - 12)
    if (no_value) emit_hex_bytes("0C 02");          // movi.n a2, 0
    emit_hex_bytes("90 00 00");                     // retw
}

// ---------- back end RISC-V: ESP32-C3, ESP32-S31 ----------
// The code of RV32IM, the same as abelle_riscv makes (the instructions of 4 bytes; the chips have the compressed ones
// too, they are not used): the value in a0 (eax of x86), a1 and a2 for a moment, t0 and t1 for an address, the stack
// in sp, the frame of a function in s0 (its locals from s0 + 0 up, then the saved s0 and ra, then the parameters, as
// on Thumb from r7), calls by jal (the return address in ra). A number of 12 bits is an addi, a larger one lui and
// addi; an address in the data is always lui and addi (layout_riscv puts it in). A jump is a jal (+-1 MB), a
// conditional one a short branch over a jal. Division and its rest: div, divu, rem, remu of the M extension. A
// function of the console (#pragma at) is called as the RISC-V ABI calls: its arguments in a0 .. a7, its value in a0
// (jalr); it keeps s0 and sp.

enum { RV_ZERO = 0, RV_RA = 1, RV_SP = 2, RV_T0 = 5, RV_T1 = 6, RV_S0 = 8, RV_A0 = 10, RV_A1 = 11, RV_A2 = 12 };

void rv_word(unsigned w) {
    emit_u32(w);
}

// the instruction types: R (two registers), I (an immediate of 12 bits), S (a store), U (lui)
void rv_r(int f7, int rs2, int rs1, int f3, int rd, int op) {
    rv_word((unsigned)((f7 << 25) | (rs2 << 20) | (rs1 << 15) | (f3 << 12) | (rd << 7) | op));
}

void rv_i(int imm, int rs1, int f3, int rd, int op) {
    rv_word(((unsigned)(imm & 0xFFF) << 20) | (unsigned)((rs1 << 15) | (f3 << 12) | (rd << 7) | op));
}

void rv_s(int imm, int rs2, int rs1, int f3) {
    rv_word(((unsigned)((imm >> 5) & 0x7F) << 25) | (unsigned)((rs2 << 20) | (rs1 << 15) | (f3 << 12) |
            ((imm & 31) << 7) | 0x23));
}

// a branch of funct3 f3 (beq 0, bne 1, blt 4, bge 5, bltu 6, bgeu 7) to here + d (d small, even)
void rv_branch(int f3, int rs1, int rs2, int d) {
    rv_word(((unsigned)((d >> 12) & 1) << 31) | (unsigned)((((d >> 5) & 0x3F) << 25) | (rs2 << 20) | (rs1 << 15) |
            (f3 << 12) | (((d >> 1) & 15) << 8) | (((d >> 11) & 1) << 7) | 0x63));
}

void rv_addi(int rd, int rs1, int imm) {
    rv_i(imm, rs1, 0, rd, 0x13);
}

void rv_lw(int rd, int rs1, int imm) {
    rv_i(imm, rs1, 2, rd, 0x03);
}

void rv_sw(int rs2, int rs1, int imm) {
    rv_s(imm, rs2, rs1, 2);
}

// an operation of two registers (funct7, funct3: add 0 0, sub 0x20 0, sll 0 1, slt 0 2, sltu 0 3, xor 0 4, srl 0 5,
// sra 0x20 5, or 0 6, and 0 7; mul 1 0, div 1 4, divu 1 5, rem 1 6, remu 1 7)
void rv_op(int f7, int f3, int rd, int rs1, int rs2) {
    rv_r(f7, rs2, rs1, f3, rd, 0x33);
}

void rv_lui(int rd, unsigned hi) {
    rv_word(((hi & 0xFFFFF) << 12) | (unsigned)((rd << 7) | 0x37));
}

// a number into reg: addi (-2048 .. 2047), else lui and addi (the low 12 bits signed: lui takes the carry)
void rv_number_to(int reg, unsigned v) {
    int n = (int)v;
    if (n >= -2048 && n <= 2047) {
        rv_addi(reg, RV_ZERO, n);                   // li reg, n
        return;
    }
    int lo = n & 0xFFF;
    if (lo >= 2048) lo -= 4096;
    rv_lui(reg, (v - (unsigned)lo) >> 12);
    if (lo != 0) rv_addi(reg, reg, lo);
}

// the address of symbol or string val (kind FX_SYM, FX_STR, FX_BSS) into reg: lui and addi, layout puts it in
void rv_data(int reg, int kind, int val) {
    add_fixup(kind, val);
    rv_lui(reg, 0);
    rv_addi(reg, reg, 0);
}

// lw a0 (store: sw a0) with the local or parameter at off
void rv_frame_access(int store, int off) {
    int o = thumb_place(off), base = RV_S0;
    if (o > 2047) {
        rv_number_to(RV_T0, (unsigned)o);
        rv_op(0, 0, RV_T0, RV_T0, RV_S0);           // add t0, t0, s0
        base = RV_T0;
        o = 0;
    }
    if (store) rv_sw(RV_A0, base, o);
    else rv_lw(RV_A0, base, o);
}

// jal x0 to label lab (layout puts in its offset)
void rv_j(int lab) {
    add_fixup(FX_B, lab);
    rv_word(0x6F);                                  // j lab
}

// a jump of kind k: always a jal; if a0 is 0 (or is not) a short branch over it
void rv_jump(int k, int lab) {
    if (k == JUMP_ZERO) rv_branch(1, RV_A0, RV_ZERO, 8);            // bnez a0, over the j
    else if (k == JUMP_NONZERO) rv_branch(0, RV_A0, RV_ZERO, 8);    // beqz a0, over the j
    rv_j(lab);
}

// the branch of condition cc between a0 (left) and a1 (right) to here + d
void rv_branch_cc(int cc, int d) {
    switch (cc) {
    case CC_EQUAL: rv_branch(0, RV_A0, RV_A1, d); break;            // beq a0, a1
    case CC_NOT_EQUAL: rv_branch(1, RV_A0, RV_A1, d); break;        // bne a0, a1
    case CC_LESS: rv_branch(4, RV_A0, RV_A1, d); break;             // blt a0, a1
    case CC_GREATER_EQUAL: rv_branch(5, RV_A0, RV_A1, d); break;    // bge a0, a1
    case CC_LESS_EQUAL: rv_branch(5, RV_A1, RV_A0, d); break;       // bge a1, a0
    case CC_GREATER: rv_branch(4, RV_A1, RV_A0, d); break;          // blt a1, a0
    case CC_BELOW: rv_branch(6, RV_A0, RV_A1, d); break;            // bltu a0, a1
    case CC_ABOVE_EQUAL: rv_branch(7, RV_A0, RV_A1, d); break;      // bgeu a0, a1
    case CC_BELOW_EQUAL: rv_branch(7, RV_A1, RV_A0, d); break;      // bgeu a1, a0
    default: rv_branch(6, RV_A1, RV_A0, d);                         // bltu a1, a0 (above)
    }
}

// 1 or 0 into a0 by condition cc of a0 and a1: a branch over the 0 when it holds
void rv_compare(int cc) {
    compare_mark = code_length;
    rv_addi(RV_A2, RV_ZERO, 1);                     // li a2, 1
    rv_branch_cc(cc, 8);                            // b<cc> over the next
    rv_addi(RV_A2, RV_ZERO, 0);                     // li a2, 0
    rv_addi(RV_A0, RV_A2, 0);                       // mv a0, a2
    compare_end = code_length;
    compare_cc = cc;
}

// The condition just read: a jump to label lab if it is 0. A comparison right before it (no other code, no label in
// it) is taken back to its branch: b<cc> over a j.
void rv_jump_unless(int lab) {
    if (compare_end == code_length && label_last <= compare_mark) {
        code_length = compare_mark;
        rv_branch_cc(compare_cc, 8);
        rv_j(lab);
    } else rv_jump(JUMP_ZERO, lab);
    compare_end = -1;
}

// a0 <c> a1 into a0 for the operator character c: + - * / % & | ^, < for <<, > for >> (sign: of signed numbers; the
// count of a shift modulo 32, as x86 takes it). A division by 0 gives -1 (its rest: a0) where x86 stops the program
void rv_operator(int c, int sign) {
    switch (c) {
    case '+': rv_op(0, 0, RV_A0, RV_A0, RV_A1); break;              // add
    case '-': rv_op(0x20, 0, RV_A0, RV_A0, RV_A1); break;           // sub
    case '*': rv_op(1, 0, RV_A0, RV_A0, RV_A1); break;              // mul
    case '/':
        if (sign) rv_op(1, 4, RV_A0, RV_A0, RV_A1);                 // div
        else rv_op(1, 5, RV_A0, RV_A0, RV_A1);                      // divu
        break;
    case '%':
        if (sign) rv_op(1, 6, RV_A0, RV_A0, RV_A1);                 // rem
        else rv_op(1, 7, RV_A0, RV_A0, RV_A1);                      // remu
        break;
    case '&': rv_op(0, 7, RV_A0, RV_A0, RV_A1); break;              // and
    case '|': rv_op(0, 6, RV_A0, RV_A0, RV_A1); break;              // or
    case '^': rv_op(0, 4, RV_A0, RV_A0, RV_A1); break;              // xor
    case '<': rv_op(0, 1, RV_A0, RV_A0, RV_A1); break;              // sll
    default:
        if (sign) rv_op(0x20, 5, RV_A0, RV_A0, RV_A1);              // sra
        else rv_op(0, 5, RV_A0, RV_A0, RV_A1);                      // srl
    }
}

// a0 <c> v for a number v: + - & | ^ of 12 bits and the shifts directly, else v into a1 and rv_operator
void rv_operator_number(int c, int sign, unsigned v) {
    int n = (int)v;
    if (c == '-') n = -n;
    int small = n >= -2048 && n <= 2047;
    if (c == '<' || c == '>') {
        n = (int)v & 31;
        if (c == '<') rv_i(n, RV_A0, 1, RV_A0, 0x13);              // slli a0, a0, n
        else if (sign) rv_i(0x400 + n, RV_A0, 5, RV_A0, 0x13);     // srai a0, a0, n
        else rv_i(n, RV_A0, 5, RV_A0, 0x13);                       // srli a0, a0, n
    } else if ((c == '+' || c == '-') && small) rv_addi(RV_A0, RV_A0, n);
    else if (c == '&' && small) rv_i(n, RV_A0, 7, RV_A0, 0x13);     // andi
    else if (c == '|' && small) rv_i(n, RV_A0, 6, RV_A0, 0x13);     // ori
    else if (c == '^' && small) rv_i(n, RV_A0, 4, RV_A0, 0x13);     // xori
    else {
        rv_number_to(RV_A1, v);
        rv_operator(c, sign);
    }
}

// sp up (sub 0) or down (sub 1) by n bytes, a multiple of 4: 2044 at most at once
void rv_move_sp(int sub, int n) {
    while (n > 0) {
        int b = n;
        if (b > 2044) b = 2044;
        if (sub) rv_addi(RV_SP, RV_SP, -b);
        else rv_addi(RV_SP, RV_SP, b);
        n -= b;
    }
}

// An element behind a pointer: the pointer is on the stack, the index in a0; size an access_size (1 a char, 2 and 3
// an unsigned short and a short, 4 an int)
void rv_element_load(int size) {
    rv_lw(RV_A1, RV_SP, 0);                         // lw a1, 0(sp) (the pointer)
    rv_addi(RV_SP, RV_SP, 4);
    if (size == 4) rv_i(2, RV_A0, 1, RV_A0, 0x13);  // slli a0, a0, 2
    if (size == 2 || size == 3) rv_i(1, RV_A0, 1, RV_A0, 0x13);    // slli a0, a0, 1
    rv_op(0, 0, RV_A1, RV_A1, RV_A0);               // add a1, a1, a0
    if (size == 1) rv_i(0, RV_A1, 4, RV_A0, 0x03); // lbu a0, 0(a1)
    else if (size == 2) rv_i(0, RV_A1, 5, RV_A0, 0x03);            // lhu a0, 0(a1)
    else if (size == 3) rv_i(0, RV_A1, 1, RV_A0, 0x03);            // lh a0, 0(a1)
    else rv_lw(RV_A0, RV_A1, 0);                    // lw a0, 0(a1)
}

// p[i] += e: [sp] = the index, [sp + 4] = the pointer (they stay); the element into a0
void rv_element_peek(int size) {
    rv_lw(RV_A1, RV_SP, 0);                         // lw a1, 0(sp) (the index)
    rv_lw(RV_A2, RV_SP, 4);                         // lw a2, 4(sp) (the pointer)
    if (size == 4) rv_i(2, RV_A1, 1, RV_A1, 0x13);  // slli a1, a1, 2
    if (size == 2 || size == 3) rv_i(1, RV_A1, 1, RV_A1, 0x13);    // slli a1, a1, 1
    rv_op(0, 0, RV_A2, RV_A2, RV_A1);               // add a2, a2, a1
    if (size == 1) rv_i(0, RV_A2, 4, RV_A0, 0x03); // lbu a0, 0(a2)
    else if (size == 2) rv_i(0, RV_A2, 5, RV_A0, 0x03);            // lhu a0, 0(a2)
    else if (size == 3) rv_i(0, RV_A2, 1, RV_A0, 0x03);            // lh a0, 0(a2)
    else rv_lw(RV_A0, RV_A2, 0);                    // lw a0, 0(a2)
}

// p[i] = e: the value in a0 into the element; the index and the pointer from the stack
void rv_element_store(int size) {
    rv_lw(RV_A1, RV_SP, 0);                         // lw a1, 0(sp) (the index)
    rv_lw(RV_A2, RV_SP, 4);                         // lw a2, 4(sp) (the pointer)
    rv_addi(RV_SP, RV_SP, 8);
    if (size == 4) rv_i(2, RV_A1, 1, RV_A1, 0x13);  // slli a1, a1, 2
    if (size == 2 || size == 3) rv_i(1, RV_A1, 1, RV_A1, 0x13);    // slli a1, a1, 1
    rv_op(0, 0, RV_A2, RV_A2, RV_A1);               // add a2, a2, a1
    if (size == 1) rv_s(0, RV_A0, RV_A2, 0);        // sb a0, 0(a2)
    else if (size == 2 || size == 3) rv_s(0, RV_A0, RV_A2, 1);     // sh a0, 0(a2)
    else rv_sw(RV_A0, RV_A2, 0);                    // sw a0, 0(a2)
}

// a call of function s, its n arguments on the stack (the first one deepest); its value in a0. A function of the
// console (#pragma at): its arguments into a0 .. a7, its address into t0, jalr
void rv_call(int s, int n) {
    if (syms[s].kind == SK_AT) {
        for (int i = 0; i < n; i++) rv_lw(RV_A0 + i, RV_SP, 4 * (n - 1 - i));
        rv_number_to(RV_T0, (unsigned)syms[s].value);
        rv_i(0, RV_T0, 0, RV_RA, 0x67);             // jalr ra, 0(t0)
    } else {
        add_fixup(FX_FUNC, s);
        rv_word(0xEF);                              // jal ra, function
    }
    rv_move_sp(0, 4 * n);
}

// the frame: ra and s0 onto the stack, sp below the most locals of the function, s0 = sp
void rv_frame(int most) {
    frame_slots = most;
    rv_addi(RV_SP, RV_SP, -8);
    rv_sw(RV_RA, RV_SP, 4);                         // sw ra, 4(sp)
    rv_sw(RV_S0, RV_SP, 0);                         // sw s0, 0(sp)
    rv_move_sp(1, 4 * most);
    rv_addi(RV_S0, RV_SP, 0);                       // mv s0, sp
}

// return: sp behind the locals, s0 and ra back
void rv_epilogue() {
    rv_addi(RV_SP, RV_S0, 0);                       // mv sp, s0
    rv_move_sp(0, 4 * frame_slots);
    rv_lw(RV_RA, RV_SP, 4);
    rv_lw(RV_S0, RV_SP, 0);
    rv_addi(RV_SP, RV_SP, 8);
    rv_i(0, RV_RA, 0, RV_ZERO, 0x67);               // ret
}

// The start of the program (at the start of the RAM of the programs): the console (and the debugger) calls it as a
// function (jalr), a0 the text of the arguments: the arrays to 0 (they are not in the file: layout_riscv), main, then
// back with its value as the code (void main: 0; the console says "Program ended (code n)"); exit(n) of the console
// ends it from any depth.
void rv_program_start(int m, int no_value) {
    rv_addi(RV_SP, RV_SP, -16);
    rv_sw(RV_RA, RV_SP, 12);                        // sw ra, 12(sp)
    rv_sw(RV_S0, RV_SP, 8);                         // sw s0, 8(sp)
    rv_data(RV_T0, FX_BSS, 0);                      // t0: the start of the arrays
    rv_data(RV_T1, FX_BSS, 1);                      // t1: their end
    rv_branch(7, RV_T0, RV_T1, 16);                 // bgeu t0, t1, over the loop
    rv_sw(RV_ZERO, RV_T0, 0);                       // sw zero, 0(t0)
    rv_addi(RV_T0, RV_T0, 4);
    rv_word(0xFF5FF06F);                            // j back to the bgeu (-12)
    add_fixup(FX_FUNC, m);
    rv_word(0xEF);                                  // jal ra, main
    if (no_value) rv_addi(RV_A0, RV_ZERO, 0);       // li a0, 0
    rv_lw(RV_S0, RV_SP, 8);
    rv_lw(RV_RA, RV_SP, 12);
    rv_addi(RV_SP, RV_SP, 16);
    rv_i(0, RV_RA, 0, RV_ZERO, 0x67);               // ret
}

// ---------- back end WebAssembly: wasm32-wasi ----------
// The model of x86 with 32 bits in a module of wasm32: the value in the local $a (eax), the second one of an
// operation in $b (ecx), $c for a moment, the frame of a function in $fp (its locals from $fp + 0 up, 8 bytes free,
// then the parameters, as on Thumb from r7), the stack in the linear memory with its pointer in the global $sp (a
// value that waits for its operator, the arguments of a call). Each function of the program has the type () -> i32:
// its arguments are on the stack in the memory, its value is the value of the function (void: what $a has). A
// function without a body is an import of WASI (wasi_snapshot_preview1, or the module of #pragma import above it):
// its arguments from the stack onto the stack of wasm, its type (i32, ...) -> i32 (void: no value).
// WebAssembly has no free jumps: a function is one loop around blocks, one block per label; a br_table at the start
// goes by the local $pc to the end of a block, where the code of its label goes on. A jump puts the number of the
// label into $pc and goes back to the loop (br): every label has the stack of wasm empty, as the code of each
// operation leaves it. The numbers that are known only later (a label, a function, an address) are LEB128 of 5 bytes
// (fixups); the head of a function (its locals, the loop, the blocks, the br_table) goes in front of it at its end.

enum { WA_PC = 0, WA_A = 1, WA_B = 2, WA_C = 3, WA_FP = 4 };
// where the data begins in the memory, the room of the stack above it
enum { WASM_DATA = 1024, WASM_STACK = 1048576 };

// the functions of the module in the code: their start (the first one _start) and their symbol (-1: _start)
int *wasm_func_start = 0, *wasm_func_sym = 0, wasm_func_count = 0;

void wasm_add_func(int s, int start) {
    wasm_func_start = ensure_room_int(wasm_func_start, wasm_func_count);
    wasm_func_sym = ensure_room_int(wasm_func_sym, wasm_func_count);
    wasm_func_start[wasm_func_count] = start;
    wasm_func_sym[wasm_func_count] = s;
    wasm_func_count++;
}

// a number as LEB128 without and with a sign
void wasm_uleb(unsigned v) {
    while (v >= 128) {
        emit_byte((int)(v & 127) | 128);
        v >>= 7;
    }
    emit_byte((int)v);
}

void wasm_sleb(int v) {
    while (1) {
        int b = v & 127;
        v >>= 7;
        if ((v == 0 && (b & 64) == 0) || (v == -1 && (b & 64) != 0)) {
            emit_byte(b);
            return;
        }
        emit_byte(b | 128);
    }
}

// a number of 5 bytes that layout (or the end of the function) puts in
void wasm_fixup(int kind, int val) {
    add_fixup(kind, val);
    emit_hex_bytes("80 80 80 80 00");
}

// v as LEB128 of 5 bytes at p of buf (as a number with a sign: the bits above 31 as bit 31)
void wasm_put_leb5(char *buf, int p, unsigned v) {
    for (int i = 0; i < 4; i++) {
        buf[p + i] = (int)(v & 127) | 128;
        v >>= 7;
    }
    buf[p + 4] = (int)(v & 15) | (((int)(v >> 3) & 1) * 0x70);
}

// i32.const v
void wasm_const(int v) {
    emit_byte(0x41);
    wasm_sleb(v);
}

// $sp += n
void wasm_move_sp(int n) {
    emit_hex_bytes("23 00");                        // global.get $sp
    wasm_const(n);
    emit_hex_bytes("6A 24 00");                     // i32.add; global.set $sp
}

// the jump to label lab: $pc = its number, br to the loop (inner: the ifs around it)
void wasm_br(int lab, int inner) {
    emit_byte(0x41);                                // i32.const the number of the label
    wasm_fixup(FX_LABEL, lab);
    emit_hex_bytes("21 00 0C");                     // local.set $pc; br the loop
    wasm_fixup(FX_DEPTH, wasm_pieces - inner);
}

// a jump of kind k: if $a is 0 (or is not) an if around it
void wasm_jump(int k, int lab) {
    if (k == JUMP) {
        wasm_br(lab, 0);
        return;
    }
    emit_hex_bytes("20 01");                        // local.get $a
    if (k == JUMP_ZERO) emit_byte(0x45);            // i32.eqz
    emit_hex_bytes("04 40");                        // if
    wasm_br(lab, 1);
    emit_byte(0x0B);                                // end
}

// the instruction of operator c of i32 (sign: of signed numbers)
int wasm_op(int c, int sign) {
    switch (c) {
    case '+': return 0x6A;
    case '-': return 0x6B;
    case '*': return 0x6C;
    case '/': return 0x6E - sign;                   // i32.div_s, i32.div_u
    case '%': return 0x70 - sign;                   // i32.rem_s, i32.rem_u
    case '&': return 0x71;
    case '|': return 0x72;
    case '^': return 0x73;
    case '<': return 0x74;                          // i32.shl (the count modulo 32, as x86 takes it)
    }
    return 0x76 - sign;                             // i32.shr_s, i32.shr_u
}

// the comparison of condition cc
int wasm_compare_op(int cc) {
    switch (cc) {
    case CC_EQUAL: return 0x46;
    case CC_NOT_EQUAL: return 0x47;
    case CC_LESS: return 0x48;
    case CC_BELOW: return 0x49;
    case CC_GREATER: return 0x4A;
    case CC_ABOVE: return 0x4B;
    case CC_LESS_EQUAL: return 0x4C;
    case CC_BELOW_EQUAL: return 0x4D;
    case CC_GREATER_EQUAL: return 0x4E;
    }
    return 0x4F;                                    // i32.ge_u (above or equal)
}

// $a = $a <op> the right side (b 1: $b; else the number v)
void wasm_operate(int op, int b, unsigned v) {
    emit_hex_bytes("20 01");                        // local.get $a
    if (b) emit_hex_bytes("20 02");                 // local.get $b
    else wasm_const((int)v);
    emit_byte(op);
    emit_hex_bytes("21 01");                        // local.set $a
}

// $a = $a <cc> the right side as 1 or 0; a condition right behind it takes the comparison itself
void wasm_compare(int cc, int b, unsigned v) {
    compare_mark = code_length;
    wasm_operate(wasm_compare_op(cc), b, v);
    compare_end = code_length;
}

// The condition just read: a jump to label lab if it is 0. A comparison right before it (no label in it) leaves its
// 1 or 0 on the stack of wasm instead of $a.
void wasm_jump_unless(int lab) {
    if (compare_end == code_length && label_last <= compare_mark) {
        code_length -= 2;                           // (the local.set $a)
        emit_hex_bytes("45 04 40");                 // i32.eqz; if
        wasm_br(lab, 1);
        emit_byte(0x0B);
    } else wasm_jump(JUMP_ZERO, lab);
    compare_end = -1;
}

// the address of an element: the pointer from the stack (at sp + at), the index in $a (or on the stack at sp: index_sp)
void wasm_element_address(int size, int at, int index_sp) {
    emit_hex_bytes("23 00 28 02");                  // global.get $sp; i32.load (the pointer)
    wasm_uleb((unsigned)at);
    if (index_sp) emit_hex_bytes("23 00 28 02 00"); // the index from the stack
    else emit_hex_bytes("20 01");                   // local.get $a
    if (size == 4) emit_hex_bytes("41 02 74");      // i32.const 2; i32.shl
    if (size == 2 || size == 3) emit_hex_bytes("41 01 74");        // i32.const 1; i32.shl
    emit_byte(0x6A);                                // i32.add
}

void wasm_element_load(int size) {
    wasm_element_address(size, 0, 0);
    if (size == 1) emit_hex_bytes("2D 00 00");      // i32.load8_u
    else if (size == 2) emit_hex_bytes("2F 01 00"); // i32.load16_u
    else if (size == 3) emit_hex_bytes("2E 01 00"); // i32.load16_s
    else emit_hex_bytes("28 02 00");                // i32.load
    emit_hex_bytes("21 01");
    wasm_move_sp(4);
}

// p[i] += e: [sp] = the index, [sp + 4] = the pointer (they stay); the element into $a
void wasm_element_peek(int size) {
    wasm_element_address(size, 4, 1);
    if (size == 1) emit_hex_bytes("2D 00 00");
    else if (size == 2) emit_hex_bytes("2F 01 00");
    else if (size == 3) emit_hex_bytes("2E 01 00");
    else emit_hex_bytes("28 02 00");
    emit_hex_bytes("21 01");
}

// p[i] = e: $a into the element; the index and the pointer from the stack
void wasm_element_store(int size) {
    wasm_element_address(size, 4, 1);
    emit_hex_bytes("20 01");
    if (size == 1) emit_hex_bytes("3A 00 00");      // i32.store8
    else if (size == 2 || size == 3) emit_hex_bytes("3B 01 00");   // i32.store16
    else emit_hex_bytes("36 02 00");                // i32.store
    wasm_move_sp(8);
}

// The parameters of 64 bits of a function of WASI (bit i: parameter i is an i64): a position in a file, the rights
// of path_open, the precision of the clock. The program passes an int, widened with its sign (-1: all bits).
int wasm_i64_params(int s) {
    int k = syms[s].name;
    if (tok_is(k, "path_open")) return 0x60;                // rights_base, rights_inheriting
    if (tok_is(k, "fd_seek") || tok_is(k, "clock_time_get") || tok_is(k, "fd_filestat_set_size")) return 2;
    if (tok_is(k, "fd_pread") || tok_is(k, "fd_pwrite")) return 8;
    return 0;
}

// the type of import s: 2 n + value, its parameters of 64 bits from bit 8 on
int wasm_import_key(int s) {
    return (wasm_i64_params(s) << 8) + 2 * syms[s].param_count + (syms[s].type != TY_NONE);
}

// a call of function s, its n arguments on the stack (the first one deepest); its value into $a. An import of WASI
// takes them on the stack of wasm, the first one first. Two functions without a body are instructions, no imports:
// wasm_memory_size() (the pages of 64 KB of the memory) and wasm_memory_grow(pages) (the number before, -1: none).
void wasm_call(int s, int n) {
    if (syms[s].kind == SK_EXTERN && tok_is(syms[s].name, "wasm_memory_size")) {
        emit_hex_bytes("3F 00 21 01");              // memory.size; local.set $a
        if (n > 0) wasm_move_sp(4 * n);
        return;
    }
    if (syms[s].kind == SK_EXTERN && tok_is(syms[s].name, "wasm_memory_grow")) {
        emit_hex_bytes("23 00 28 02 00 40 00 21 01");   // the pages from the stack; memory.grow; local.set $a
        wasm_move_sp(4 * n);
        return;
    }
    if (syms[s].kind == SK_EXTERN) {
        int wide_params = wasm_i64_params(s);
        for (int i = 0; i < n; i++) {
            emit_hex_bytes("23 00 28 02");          // global.get $sp; i32.load (argument i)
            wasm_uleb((unsigned)(4 * (n - 1 - i)));
            if ((wide_params >> i) & 1) emit_byte(0xAC);    // i64.extend_i32_s
        }
        emit_byte(0x10);                            // call
        wasm_fixup(FX_EXT, s);
        if (syms[s].type != TY_NONE) emit_hex_bytes("21 01");
    } else {
        emit_byte(0x10);
        wasm_fixup(FX_FUNC, s);
        emit_hex_bytes("21 01");
    }
    if (n > 0) wasm_move_sp(4 * n);
}

// the frame: $sp below 8 bytes and the most locals of the function, $fp = $sp
void wasm_frame(int most) {
    frame_slots = most;
    wasm_pieces = 0;
    emit_hex_bytes("23 00");                        // global.get $sp
    wasm_const(8 + 4 * most);
    emit_hex_bytes("6B 22 04 24 00");               // i32.sub; local.tee $fp; global.set $sp
}

// return: $sp behind the frame, the value $a
void wasm_epilogue() {
    emit_hex_bytes("20 04");                        // local.get $fp
    wasm_const(8 + 4 * frame_slots);
    emit_hex_bytes("6A 24 00 20 01 0F");            // i32.add; global.set $sp; local.get $a; return
}

// _start, the first function of the module: main, then proc_exit of WASI with its value (void main: 0)
void wasm_program_start(int m, int no_value) {
    wasm_add_func(-1, code_length);
    emit_hex_bytes("00 10");                        // no locals; call main
    wasm_fixup(FX_FUNC, m);
    if (no_value) emit_hex_bytes("1A 41 00");       // drop; i32.const 0
    emit_byte(0x10);                                // call proc_exit
    wasm_fixup(FX_EXIT, 0);
    emit_byte(0x0B);                                // end
}

// ---------- back end A64: Windows on ARM64, Linux ARM64 (the same code in an ELF) ----------
// The value in w0 (eax of x86), w1 and w2 for a moment, x16 and x17 for an address, the stack in sp, the frame of a
// function in x29 (its locals from x29 + 0 up, then the saved x29 and x30, then the parameters, as on Thumb from r7).
// sp stays a multiple of 16 (the processor checks it at each access), so a value on the stack takes 16 bytes. The
// pointers are 32 bits as everywhere in cbelle: Windows puts the program, its stack and its heap below 2 GB (the exe
// does not say it takes more), a w register written clears the upper half of its x register. Calls by bl (the return
// address in x30); a function of a DLL as Windows on ARM64 calls it: its arguments in x0 .. x7, its address from the
// import table (adrp and ldr x16), blr. An address in the program is always adrp and add (or ldr) from the pc: Windows
// may put the exe anywhere (below 2 GB), it has no relocations. Each instruction has 4 bytes.

void a64(unsigned w) {
    emit_u32(w);
}

// an instruction on the value: with the bit sf (the x registers, 64 bits) for a long long (wide)
void a64w(unsigned w) {
    if (wide) w = w | 0x80000000;
    a64(w);
}

// a number into w<reg>: movz (16 bits, low or high), movn (the upper 16 bits all ones), else movz and movk
void a64_number_to(int reg, unsigned v) {
    unsigned r = (unsigned)reg, lo = v & 0xFFFF, hi = v >> 16;
    if (hi == 0) a64(0x52800000 | (lo << 5) | r);                       // movz w, #lo
    else if (hi == 0xFFFF) a64(0x12800000 | ((lo ^ 0xFFFF) << 5) | r);  // movn w, #~lo
    else if (lo == 0) a64(0x52A00000 | (hi << 5) | r);                  // movz w, #hi, lsl 16
    else {
        a64(0x52800000 | (lo << 5) | r);                                // movz w, #lo
        a64(0x72A00000 | (hi << 5) | r);                                // movk w, #hi, lsl 16
    }
}

// the bytes of the locals of the function: its slots of 4 bytes, rounded up to 16
int a64_locals() {
    return (4 * frame_slots + 15) / 16 * 16;
}

// the place from x29 of a local (off -4, -8 ... of x86: x29 + 0, 4 ...) or a parameter (off 8, 12 ...: behind the
// locals, the saved x29 and x30, 16 bytes for each one, the last one nearest)
int a64_place(int off) {
    if (off < 0) return -off - 4;
    return a64_locals() + 16 + 4 * (off - 8);
}

// sp up (sub 0) or down (sub 1) by n bytes, a multiple of 16: 4080 at most at once
void a64_move_sp(int sub, int n) {
    while (n > 0) {
        int b = n;
        if (b > 4080) b = 4080;
        if (sub) a64(0xD10003FF | ((unsigned)b << 10));                 // sub sp, sp, #b
        else a64(0x910003FF | ((unsigned)b << 10));                     // add sp, sp, #b
        n -= b;
    }
}

// a jump of kind k to label lab: b, cbz w0 or cbnz w0 (layout puts in the offset)
void a64_jump(int k, int lab) {
    add_fixup(FX_LABEL, lab);
    if (k == JUMP) a64(0x14000000);                                     // b lab
    else if (k == JUMP_ZERO) a64(0x34000000);                           // cbz w0, lab
    else a64(0x35000000);                                               // cbnz w0, lab
}

// the address of a function of a DLL (kind FX_EXT, symbol s; FX_EXIT: ExitProcess) into x16: adrp and ldr from its
// slot of the import table
void a64_import_to_x16(int kind, int s) {
    add_fixup(kind, s);
    a64(0x90000010);                                                    // adrp x16, slot
    a64(0xF9400210);                                                    // ldr x16, [x16, :lo12:slot]
}

// the frame: x29 and x30 onto the stack, sp below the most locals of the function, x29 = sp
void a64_frame(int most) {
    frame_slots = most;
    a64(0xA9BF7BFD);                                                    // stp x29, x30, [sp, #-16]!
    a64_move_sp(1, a64_locals());
    a64(0x910003FD);                                                    // mov x29, sp
}

// a function Windows calls (__stdcall, windows-arm64): the room of its parameters below the frame, else -1; its value
// is a long long (no sxtw at its end)
int a64_callback_room = -1, a64_callback_wide = 0;

// return: sp behind the locals, x29 and x30 back; a function Windows calls: the value with its sign in x0, the room
// of its parameters off
void a64_epilogue() {
    a64(0x910003BF);                                                    // mov sp, x29
    a64_move_sp(0, a64_locals());
    a64(0xA8C17BFD);                                                    // ldp x29, x30, [sp], #16
    if (a64_callback_room >= 0) {
        if (!a64_callback_wide) a64(0x93407C00);                        // sxtw x0, w0
        a64_move_sp(0, a64_callback_room);
    }
    a64(0xD65F03C0);                                                    // ret
}

// The entry of a function Windows calls (windows-arm64), in front of its frame: Windows passes the first 8 arguments
// in x0 .. x7, the others in 8 bytes each from sp up; cBelle's parameters lie in 16 bytes each above the frame, the
// first one nearest (as __stdcall pushes them). Room for the n parameters of function s, each one into its place
// (a long long whole: str x).
void a64_callback_entry(int s) {
    int n = syms[s].param_count;
    a64_callback_room = 16 * n;
    a64_callback_wide = wide_type(syms[s].type);
    a64_move_sp(1, 16 * n);
    for (int i = 0; i < n; i++) {
        unsigned to = (unsigned)(4 * i);                                // str w, [sp, #16 i]: in units of 4
        unsigned store = 0xB90003E0 | (to << 10);                       // str w<i>, [sp, #16 i]
        if (wide_type(param_types[syms[s].first_param + i])) store = 0xF90003E0 | ((to / 2) << 10);  // str x<i>
        if (i < 8) a64(store | (unsigned)i);
        else {
            unsigned from = (unsigned)((16 * n + 8 * (i - 8)) / 8);
            a64(0xF94003E9 | (from << 10));                             // ldr x9, [sp, #16 n + 8 (i - 8)]
            a64(store | 9);                                             // str w9, [sp, #16 i]
        }
    }
}

// the value w0 onto the stack (16 bytes), and the value on the stack into w<reg> (off it)
void a64_push() {
    if (wide) a64(0xF81F0FE0);                                          // str x0, [sp, #-16]!
    else a64(0xB81F0FE0);                                               // str w0, [sp, #-16]!
}

void a64_pop(int reg) {
    if (wide) a64(0xF84107E0 | (unsigned)reg);                          // ldr x<reg>, [sp], #16
    else a64(0xB84107E0 | (unsigned)reg);                               // ldr w<reg>, [sp], #16
}

// the address of symbol or string val (kind FX_SYM, FX_STR) into x<reg>: adrp and add, layout puts them in
void a64_data(int reg, int kind, int val) {
    unsigned r = (unsigned)reg;
    add_fixup(kind, val);
    a64(0x90000000 | r);                                                // adrp x<reg>, val
    a64(0x91000000 | (r << 5) | r);                                     // add x<reg>, x<reg>, :lo12:val
}

// the address of symbol or string val as a value of the program (a pointer) into w<reg>; based(): its offset to x28
void a64_pointer(int reg, int kind, int val) {
    a64_data(reg, kind, val);
    unsigned r = (unsigned)reg;
    if (based()) a64(0x4B1C0000 | (r << 5) | r);                       // sub w<reg>, w<reg>, w28
}

// ldr w0 (store: str w0) with the global variable s: adrp x17 and the place of 12 bits in the ldr / str
void a64_global(int s, int store) {
    if (wide) {
        // a long long: its address into x17, then ldr / str x0 (the place of 12 bits of a 64-bit ldr counts in 8s)
        a64_data(17, FX_SYM, s);
        if (store) a64(0xF9000220);                                     // str x0, [x17]
        else a64(0xF9400220);                                           // ldr x0, [x17]
        return;
    }
    add_fixup(FX_SYM, s);
    a64(0x90000011);                                                    // adrp x17, s
    if (store) a64(0xB9000220);                                         // str w0, [x17, :lo12:s]
    else a64(0xB9400220);                                               // ldr w0, [x17, :lo12:s]
}

// ldr w0 (store: str w0) with the local or parameter at off: from x29 directly up to 16380, else through w17
void a64_frame_access(int store, int off) {
    int o = a64_place(off);
    if (wide) {
        // a long long: a local has its two slots from 4 below the place of off (on a multiple of 8), a parameter its 16
        // bytes; ldr / str x0
        if (off < 0) o -= 4;
        if (o <= 32760) {
            if (store) a64(0xF90003A0 | ((unsigned)(o / 8) << 10));    // str x0, [x29, #o]
            else a64(0xF94003A0 | ((unsigned)(o / 8) << 10));           // ldr x0, [x29, #o]
        } else {
            a64_number_to(17, (unsigned)o);
            if (store) a64(0xF8316BA0);                                 // str x0, [x29, x17]
            else a64(0xF8716BA0);                                       // ldr x0, [x29, x17]
        }
        return;
    }
    if (o <= 16380) {
        if (store) a64(0xB90003A0 | ((unsigned)(o / 4) << 10));        // str w0, [x29, #o]
        else a64(0xB94003A0 | ((unsigned)(o / 4) << 10));               // ldr w0, [x29, #o]
    } else {
        a64_number_to(17, (unsigned)o);
        if (store) a64(0xB8316BA0);                                     // str w0, [x29, x17]
        else a64(0xB8716BA0);                                           // ldr w0, [x29, x17]
    }
}

// the condition of A64 for the condition cc of x86 (eq 0, ne 1, hs 2, lo 3, hi 8, ls 9, ge 10, lt 11, gt 12, le 13)
int a64_cond(int cc) {
    if (cc == CC_EQUAL) return 0;
    if (cc == CC_NOT_EQUAL) return 1;
    if (cc == CC_ABOVE_EQUAL) return 2;
    if (cc == CC_BELOW) return 3;
    if (cc == CC_ABOVE) return 8;
    if (cc == CC_BELOW_EQUAL) return 9;
    if (cc == CC_GREATER_EQUAL) return 10;
    if (cc == CC_LESS) return 11;
    if (cc == CC_GREATER) return 12;
    return 13;
}

// 1 or 0 into w0 by condition cc of the cmp just written: cset (its place for a64_jump_unless)
void a64_cset(int cc) {
    compare_mark = code_length;
    a64(0x1A9F07E0 | ((unsigned)(a64_cond(cc) ^ 1) << 12));            // cset w0, <cc>
    compare_end = code_length;
    compare_cc = cc;
}

// The condition just read: a jump to label lab if it is 0. A comparison right before it (no label after its cmp) jumps
// by the flags of its cmp: its cset is taken back, b.<not cc>.
void a64_jump_unless(int lab) {
    if (compare_end == code_length && label_last <= compare_mark) {
        code_length = compare_mark;
        add_fixup(FX_LABEL, lab);
        a64(0x54000000 | (unsigned)(a64_cond(compare_cc) ^ 1));        // b.<not cc> lab
    } else a64_jump(JUMP_ZERO, lab);
    compare_end = -1;
}

// w0 <c> w1 into w0 for the operator character c: + - * / % & | ^, < for <<, > for >> (sign: of signed numbers; the
// count of a shift modulo 32, as x86 takes it; a long long: x0, x1, modulo 64). A division by 0 gives 0 (its rest:
// w0) where x86 stops the program
void a64_operator(int c, int sign) {
    switch (c) {
    case '+': a64w(0x0B010000); break;                                   // add w0, w0, w1
    case '-': a64w(0x4B010000); break;                                   // sub w0, w0, w1
    case '*': a64w(0x1B017C00); break;                                   // mul w0, w0, w1
    case '/':
        if (sign) a64w(0x1AC10C00);                                      // sdiv w0, w0, w1
        else a64w(0x1AC10800);                                           // udiv w0, w0, w1
        break;
    case '%':
        if (sign) a64w(0x1AC10C02);                                      // sdiv w2, w0, w1
        else a64w(0x1AC10802);                                           // udiv w2, w0, w1
        a64w(0x1B018040);                                                // msub w0, w2, w1, w0
        break;
    case '&': a64w(0x0A010000); break;                                   // and w0, w0, w1
    case '|': a64w(0x2A010000); break;                                   // orr w0, w0, w1
    case '^': a64w(0x4A010000); break;                                   // eor w0, w0, w1
    case '<': a64w(0x1AC12000); break;                                   // lsl w0, w0, w1
    default:
        if (sign) a64w(0x1AC12800);                                      // asr w0, w0, w1
        else a64w(0x1AC12400);                                           // lsr w0, w0, w1
    }
}

// w0 <c> v for a number v: + and - of 12 bits and the shifts directly, else v into w1 and a64_operator
void a64_operator_number(int c, int sign, unsigned v) {
    int n = (int)v;
    if (c == '-') {
        c = '+';
        n = -n;
    }
    if ((c == '<' || c == '>') && wide) {
        unsigned k = v & 63;
        if (c == '<') a64(0xD3400000 | (((64 - k) & 63) << 16) | ((63 - k) << 10));   // lsl x0, x0, #k
        else if (sign) a64(0x9340FC00 | (k << 16));                                     // asr x0, x0, #k
        else a64(0xD340FC00 | (k << 16));                                               // lsr x0, x0, #k
    } else if (c == '<' || c == '>') {
        unsigned k = v & 31;
        if (c == '<') a64(0x53000000 | (((32 - k) & 31) << 16) | ((31 - k) << 10));   // lsl w0, w0, #k
        else if (sign) a64(0x13007C00 | (k << 16));                                     // asr w0, w0, #k
        else a64(0x53007C00 | (k << 16));                                               // lsr w0, w0, #k
    } else if (c == '+' && n >= 0 && n <= 4095) a64w(0x11000000 | ((unsigned)n << 10));  // add w0, w0, #n
    else if (c == '+' && n < 0 && n >= -4095) a64w(0x51000000 | ((unsigned)-n << 10));   // sub w0, w0, #-n
    else {
        if (c == '+') v = (unsigned)n;
        a64_number_to(1, v);
        if (wide) a64(0x93407C21);                                      // sxtw x1, w1
        a64_operator(c, sign);
    }
}

// cmp w0 and the number v: an immediate of 12 bits (cmn for a negative one), else v into w1
void a64_compare_number(int cc, unsigned v) {
    int n = (int)v;
    if (n >= 0 && n <= 4095) a64w(0x7100001F | ((unsigned)n << 10));    // cmp w0, #n
    else if (n < 0 && n >= -4095) a64w(0x3100001F | ((unsigned)-n << 10));  // cmn w0, #-n
    else {
        a64_number_to(1, v);
        if (wide) a64(0x93407C21);                                      // sxtw x1, w1
        a64w(0x6B01001F);                                               // cmp w0, w1
    }
    a64_cset(cc);
}

// the place of an element into x<reg>: w<reg> + the index in w<index> (times 4 for an int); addresses are below 2 GB,
// so 32 bits of it are the address
void a64_element_place(int reg, int index, int size) {
    unsigned r = (unsigned)reg, shift = 0;
    if (size == 4) shift = 2;
    if (size == 8) shift = 3;
    if (size == 2 || size == 3) shift = 1;
    a64(0x0B000000 | ((unsigned)index << 16) | (shift << 10) | (r << 5) | r);   // add w<reg>, w<reg>, w<index>, lsl
}

// ldr w0 (ldrb for a char) from the element at x<reg>; based(): at x28 + w<reg>
void a64_element_get(int reg, int size) {
    unsigned r = (unsigned)reg;
    if (based()) {
        if (size == 1) a64(0x38604B80 | (r << 16));                    // ldrb w0, [x28, w<reg>, uxtw]
        else if (size == 2) a64(0x78604B80 | (r << 16));               // ldrh w0, [x28, w<reg>, uxtw]
        else if (size == 3) a64(0x78E04B80 | (r << 16));               // ldrsh w0, [x28, w<reg>, uxtw]
        else if (size == 8) a64(0xF8604B80 | (r << 16));               // ldr x0, [x28, w<reg>, uxtw]
        else a64(0xB8604B80 | (r << 16));                               // ldr w0, [x28, w<reg>, uxtw]
        return;
    }
    if (size == 1) a64(0x39400000 | ((unsigned)reg << 5));              // ldrb w0, [x<reg>]
    else if (size == 2) a64(0x79400000 | ((unsigned)reg << 5));         // ldrh w0, [x<reg>]
    else if (size == 3) a64(0x79C00000 | ((unsigned)reg << 5));         // ldrsh w0, [x<reg>]
    else if (size == 8) a64(0xF9400000 | ((unsigned)reg << 5));         // ldr x0, [x<reg>]
    else a64(0xB9400000 | ((unsigned)reg << 5));                        // ldr w0, [x<reg>]
}

// An element behind a pointer: the pointer is on the stack, the index in w0; size 1 (a char) or 4 (an int)
void a64_element_load(int size) {
    a64_pop(1);                                                         // the pointer
    a64_element_place(1, 0, size);
    a64_element_get(1, size);
}

// p[i] += e: [sp] = the index, [sp + 16] = the pointer (they stay); the element into w0
void a64_element_peek(int size) {
    a64(0xB94003E1);                                                    // ldr w1, [sp] (the index)
    a64(0xB94013E2);                                                    // ldr w2, [sp, #16] (the pointer)
    a64_element_place(2, 1, size);
    a64_element_get(2, size);
}

// p[i] = e: the value in w0 into the element; the index and the pointer from the stack
void a64_element_store(int size) {
    a64_pop(1);                                                         // the index
    a64_pop(2);                                                         // the pointer
    a64_element_place(2, 1, size);
    if (based()) {
        if (size == 1) a64(0x38224B80);                                 // strb w0, [x28, w2, uxtw]
        else if (size == 2 || size == 3) a64(0x78224B80);               // strh w0, [x28, w2, uxtw]
        else if (size == 8) a64(0xF8224B80);                            // str x0, [x28, w2, uxtw]
        else a64(0xB8224B80);                                           // str w0, [x28, w2, uxtw]
        return;
    }
    if (size == 1) a64(0x39000040);                                     // strb w0, [x2]
    else if (size == 2 || size == 3) a64(0x79000040);                   // strh w0, [x2]
    else if (size == 8) a64(0xF9000040);                                // str x0, [x2]
    else a64(0xB9000040);                                               // str w0, [x2]
}

// A call of function s, its n arguments on the stack (16 bytes each, the first one deepest); its value in w0. A
// function of a DLL as Windows on ARM64 calls it: the first 8 arguments in x0 .. x7, the others in 8 bytes each
// from sp up (the room for them below the arguments); each one widened with its sign (ldrsw: a pointer is below 2
// GB, -1 stays -1); then the arguments off the stack.
void a64_call(int s, int n) {
    if (syms[s].kind != SK_EXTERN) {
        add_fixup(FX_FUNC, s);
        a64(0x94000000);                                                // bl s
        a64_move_sp(0, 16 * n);
        return;
    }
    // in registers: the first 8; macOS: only the named ones of a function with ..., the others on the stack
    int regs = 8;
    if (macos() && syms[s].varargs && syms[s].param_count < 8) regs = syms[s].param_count;
    int room = 0;
    if (n > regs) room = (8 * (n - regs) + 15) / 16 * 16;
    a64_move_sp(1, room);
    for (int i = 0; i < n; i++) {
        unsigned from = (unsigned)((room + 16 * (n - 1 - i)) / 4);
        // ldrsw x<i>, [sp, #from] (a long long: ldr x<i>, the place in 8s); from 8 on through x9 into its place
        unsigned load = 0xB98003E0 | (from << 10);
        if (arg_wide[call_base + i]) load = 0xF94003E0 | ((from / 2) << 10);
        // based(): a pointer becomes its address, x28 + the offset; 0 (NULL) stays 0
        int pointer = based() && arg_pointer[call_base + i];
        if (i < regs) {
            unsigned r = (unsigned)i;
            a64(load | r);
            if (pointer) {
                a64(0x8B204389 | (r << 16));                            // add x9, x28, w<i>, uxtw
                a64(0x7100001F | (r << 5));                             // cmp w<i>, #0
                a64(0x9A9F1120 | r);                                    // csel x<i>, x9, xzr, ne
            }
        } else {
            a64(load | 9);
            if (pointer) {
                a64(0x8B29438A);                                        // add x10, x28, w9, uxtw
                a64(0x7100013F);                                        // cmp w9, #0
                a64(0x9A9F1149);                                        // csel x9, x10, xzr, ne
            }
            a64(0xF90003E9 | ((unsigned)(i - regs) << 10));             // str x9, [sp, #8 (i - regs)]
        }
    }
    a64_import_to_x16(FX_EXT, s);
    a64(0xD63F0200);                                                    // blr x16
    // based(): a pointer it gives back becomes the offset, if it lies in the 4 GB from x28 (else 0 and -1 stay)
    if (based() && is_pointer(syms[s].type)) {
        a64(0xCB1C0009);                                                // sub x9, x0, x28
        a64(0xD360FD2A);                                                // lsr x10, x9, #32
        a64(0xF100015F);                                                // cmp x10, #0
        a64(0x1A800120);                                                // csel w0, w9, w0, eq
    }
    a64_move_sp(0, room + 16 * n);
}

// The start of the program (the entry point of the exe): main, then ExitProcess with its value (void main: 0). Linux
// and macOS: sp to the top of the own stack (high_stack). Linux: mallopt(M_MMAP_MAX, 0) first (malloc then keeps its
// blocks in the heap of brk, below 2 GB), at the end exit.
void a64_program_start(int m, int no_value) {
    if (based()) {
        add_fixup(FX_BASE, 0);
        a64(0x9000001C);                                                // adrp x28, the start of the program
        a64(0x9100039C);                                                // add x28, x28, :lo12:it
    }
    if (high_stack()) {
        add_fixup(FX_STACK, 0);
        a64(0x90000010);                                                // adrp x16, the top of the own stack
        a64(0x91000210);                                                // add x16, x16, :lo12:it
        a64(0x9100021F);                                                // mov sp, x16
    }
    if (elf()) {
        a64_number_to(0, (unsigned)-4);                                 // w0 = M_MMAP_MAX
        a64_number_to(1, 0);
        a64_import_to_x16(FX_EXIT, 1);                                  // mallopt
        a64(0xD63F0200);                                                // blr x16
    }
    add_fixup(FX_FUNC, m);
    a64(0x94000000);                                                    // bl main
    if (no_value) a64_number_to(0, 0);
    a64_import_to_x16(FX_EXIT, 0);
    a64(0xD63F0200);                                                    // blr x16
}

// ---------- back end x64: Windows x64, Linux x64 (calls of the libc: System V) ----------
// The code of x86 where its bytes mean the same in 64-bit mode (an operation of 32 bits fills the upper half of its
// register with 0, so a pointer in eax is the address in rax). Different: a push has 8 bytes (the parameters are at
// rbp + 16, 24 ...), rsp and rbp take the prefix REX.W (48), the globals, the strings and the import table are
// reached relative to rip (Windows puts the exe anywhere below 2 GB, without relocations).

// the prefix REX.W (48) in front of an operation on a long long
void rex_w() {
    if (wide) emit_byte(0x48);
}

// the place from rbp of a local (off -4, -8 ... of x86: the same) or a parameter (off 8, 12 ...: 16, 24 ...)
int x64_place(int off) {
    if (off < 0) return off;
    return 16 + 2 * (off - 8);
}

// op (8B mov eax, 89 mov to, 8D lea; the ModRM byte 05) with [rip + the place of kind val (FX_SYM, FX_STR, FX_EXT,
// FX_EXIT)]: layout puts in the distance from the end of the instruction
void x64_rip(const char *op, int kind, int val) {
    emit_hex_bytes(op);
    emit_fixup(kind, val);
}

// The start of the program (the entry point of the exe): rsp to a multiple of 16, main, then ExitProcess with its
// value in ecx (void main: 0) as Windows x64 calls: 32 bytes of room for the registers above the return address
// Linux and macOS: rsp to the top of the own stack (high_stack). Linux: mallopt(M_MMAP_MAX, 0) first (malloc then
// takes no block from mmap, which is above 4 GB, only from the heap of brk behind the program), main, exit of the
// libc with its value in edi. macOS: the same without mallopt (dyld calls the start as main; malloc of the
// libSystem stays above 4 GB)
void x64_program_start(int m, int no_value) {
    if (high_stack()) {
        emit_hex_bytes("48 8D 25");               // lea rsp, [rip + the top of the own stack] (a multiple of 16)
        emit_fixup(FX_STACK, 0);
    } else emit_hex_bytes("48 83 E4 F0");         // and rsp, -16
    if (elf()) {
        emit_hex_bytes("BF FC FF FF FF 33 F6");   // mov edi, -4 (M_MMAP_MAX); xor esi, esi
        x64_rip("FF 15", FX_EXIT, 1);             // call [rip + mallopt]
    }
    emit_hex_bytes("E8");                         // call main
    emit_fixup(FX_FUNC, m);
    if (no_value) emit_hex_bytes("33 C0");        // xor eax, eax
    if (libc_os()) emit_hex_bytes("8B F8");       // mov edi, eax
    else emit_hex_bytes("8B C8 48 83 EC 20");     // mov ecx, eax; sub rsp, 32
    x64_rip("FF 15", FX_EXIT, 0);                 // call [rip + ExitProcess] (Linux: exit)
}

// rsp down (sub 1) or up (sub 0) by n bytes: sub / add rsp, n with 8 bits up to 127, else 32
void x64_move_rsp(int sub, int n) {
    emit_byte(0x48);
    if (n <= 127) emit_byte(0x83);
    else emit_byte(0x81);
    if (sub) emit_byte(0xEC);
    else emit_byte(0xC4);
    if (n <= 127) emit_byte(n);
    else emit_u32((unsigned)n);
}

// op with the register reg (0 .. 7) and [rbx + d] (base 3) or [rsp + d] (base 4, with its SIB byte 24); d with 8
// bits up to 127, else 32
void x64_mem(const char *op, int reg, int base, int d) {
    emit_hex_bytes(op);
    if (d <= 127) emit_byte(0x40 + 8 * reg + base);
    else emit_byte(0x80 + 8 * reg + base);
    if (base == 4) emit_byte(0x24);
    if (d <= 127) emit_byte(d);
    else emit_u32((unsigned)d);
}

// A call of function s of a DLL, its n arguments on the stack (8 bytes each, the first one deepest), as Windows x64
// calls: the first four in rcx, rdx, r8, r9, the others from rsp + 32 up, 32 bytes of room for the four registers
// below them, rsp a multiple of 16 at the call. rbx keeps rsp (the DLL gives it back unchanged; the code of cBelle
// uses it nowhere else). Each argument is widened with its sign (movsxd: a pointer is below 2 GB, -1 stays -1, as
// INVALID_HANDLE_VALUE wants it); a long long is loaded whole (mov). Then rsp back and the arguments off; the value in
// eax (rax).
void x64_call(int s, int n) {
    int room = 32;
    if (n > 4) room += 8 * (n - 4);
    emit_hex_bytes("48 8B DC");                   // mov rbx, rsp
    x64_move_rsp(1, room);
    emit_hex_bytes("48 83 E4 F0");                // and rsp, -16
    for (int i = 0; i < n; i++) {
        int from = 8 * (n - 1 - i);
        const char *op = "48 63", *op_r8 = "4C 63";     // movsxd
        if (arg_wide[call_base + i]) {
            op = "48 8B";                         // mov
            op_r8 = "4C 8B";
        }
        if (i == 0) x64_mem(op, 1, 3, from);              // movsxd rcx, [rbx + from]
        else if (i == 1) x64_mem(op, 2, 3, from);         // movsxd rdx, [rbx + from]
        else if (i == 2) x64_mem(op_r8, 0, 3, from);      // movsxd r8, [rbx + from]
        else if (i == 3) x64_mem(op_r8, 1, 3, from);      // movsxd r9, [rbx + from]
        else {
            x64_mem(op, 0, 3, from);                      // movsxd rax, [rbx + from]
            x64_mem("48 89", 0, 4, 32 + 8 * (i - 4));     // mov [rsp + 32 + 8 (i - 4)], rax
        }
    }
    x64_rip("FF 15", FX_EXT, s);                  // call [rip + s]
    emit_hex_bytes("48 8B E3");                   // mov rsp, rbx
    if (n > 0) x64_move_rsp(0, 8 * n);
}

// A call of function s of the libc on Linux on x64, as the System V ABI wants it: the first six arguments in rdi, rsi,
// rdx, rcx, r8, r9, the others from rsp up, no room for the registers, rsp a multiple of 16 at the call, al the number
// of vector registers of a ... (0). As x64_call otherwise (rbx keeps rsp, each argument widened with its sign).
void sysv_call(int s, int n) {
    emit_hex_bytes("48 8B DC");                   // mov rbx, rsp
    if (n > 6) x64_move_rsp(1, 8 * (n - 6));
    emit_hex_bytes("48 83 E4 F0");                // and rsp, -16
    for (int i = 0; i < n; i++) {
        int from = 8 * (n - 1 - i);
        const char *op = "48 63", *op_r8 = "4C 63";     // movsxd (a long long: mov)
        if (arg_wide[call_base + i]) {
            op = "48 8B";
            op_r8 = "4C 8B";
        }
        if (i == 0) x64_mem(op, 7, 3, from);              // movsxd rdi, [rbx + from]
        else if (i == 1) x64_mem(op, 6, 3, from);         // movsxd rsi, [rbx + from]
        else if (i == 2) x64_mem(op, 2, 3, from);         // movsxd rdx, [rbx + from]
        else if (i == 3) x64_mem(op, 1, 3, from);         // movsxd rcx, [rbx + from]
        else if (i == 4) x64_mem(op_r8, 0, 3, from);      // movsxd r8, [rbx + from]
        else if (i == 5) x64_mem(op_r8, 1, 3, from);      // movsxd r9, [rbx + from]
        else {
            x64_mem(op, 0, 3, from);                      // movsxd rax, [rbx + from]
            x64_mem("48 89", 0, 4, 8 * (i - 6));          // mov [rsp + 8 (i - 6)], rax
        }
    }
    emit_hex_bytes("33 C0");                      // xor eax, eax (al: no vector registers)
    x64_rip("FF 15", FX_EXT, s);                  // call [rip + s]
    emit_hex_bytes("48 8B E3");                   // mov rsp, rbx
    if (n > 0) x64_move_rsp(0, 8 * n);
}

// ---------- the operations the parser calls (emit_*): each asks the target, the code of x86 is written here ----------

// a jump of kind k to label lab, always with 32 bits
void emit_jump(int k, int lab) {
    if (wasm()) {
        wasm_jump(k, lab);
        return;
    }
    if (arm64()) {
        a64_jump(k, lab);
        return;
    }
    if (riscv()) {
        rv_jump(k, lab);
        return;
    }
    if (xtensa()) {
        xtensa_jump(k, lab);
        return;
    }
    if (thumb_code()) {
        thumb_jump(k, lab);
        return;
    }
    if (k == JUMP) emit_hex_bytes("E9");              // jmp
    else if (k == JUMP_ZERO) emit_hex_bytes("0F 84"); // jz
    else emit_hex_bytes("0F 85");                     // jnz
    emit_fixup(FX_LABEL, lab);
}

// the right operand (in eax) into ecx, the left one from the stack back into eax: every binary operator finds
// its left value in eax and its right one in ecx
void emit_right_operand() {
    if (wasm()) {
        emit_hex_bytes("20 01 21 02 23 00 28 02 00 21 01");     // $b = $a; $a = [$sp]
        wasm_move_sp(4);
        return;
    }
    if (arm64()) {
        a64w(0x2A0003E1);          // mov w1, w0 (a long long: x1, x0)
        a64_pop(0);
        return;
    }
    if (riscv()) {
        rv_addi(RV_A1, RV_A0, 0);       // mv a1, a0
        rv_lw(RV_A0, RV_SP, 0);         // lw a0, 0(sp)
        rv_addi(RV_SP, RV_SP, 4);
        return;
    }
    if (xtensa()) {
        emit_hex_bytes("3D 02 28 01 4B 11");     // mov.n a3, a2; l32i.n a2, a1, 0; addi.n a1, a1, 4
        return;
    }
    if (thumb_code()) {
        thumb(0x0001);              // movs r1, r0
        thumb(0xBC01);              // pop {r0}
        return;
    }
    rex_w();
    emit_hex_bytes("8B C8 58");           // mov ecx, eax; pop eax (a long long: mov rcx, rax)
}

// op (8B mov eax, 89 mov to) with [ebp+off]: the ModRM byte 45 (8-bit offset) or 85 (32 bits); x64: [rbp + its place]
// (reg: the register or the /r of an operation in the ModRM byte, 8 reg on top of 45 and 85)
void emit_mem_ebp_reg(const char *op, int reg, int off) {
    if (x64()) off = x64_place(off);
    emit_hex_bytes(op);
    if (off >= -128 && off <= 127) {
        emit_byte(0x45 + 8 * reg);
        emit_byte(off & 255);
    } else {
        emit_byte(0x85 + 8 * reg);
        emit_u32((unsigned)off);
    }
}

void emit_mem_ebp(const char *op, int off) {
    emit_mem_ebp_reg(op, 0, off);
}

// op with [esp+off]: reg is the register in the ModRM byte (0 eax, 1 ecx); off is never negative here
void emit_mem_esp(const char *op, int reg, int off) {
    emit_hex_bytes(op);
    if (off >= 0 && off <= 127) {
        emit_byte(0x44 + 8 * reg);
        emit_byte(0x24);
        emit_byte(off);
    } else {
        emit_byte(0x84 + 8 * reg);
        emit_byte(0x24);
        emit_u32((unsigned)off);
    }
}

// op and the address of the variable of symbol s
void emit_mem_global(const char *op, int s) {
    emit_hex_bytes(op);
    emit_fixup(FX_SYM, s);
}

// the variable loaded last by emit_name (x86 and x64): where its load starts and ends, the fixups before it, the
// local (from 0) or else the global; an operator takes it from memory itself (binary)
int var_start = -1, var_end = -1, var_fixups = 0, var_local = -1, var_sym = -1;

// the value of 32 bits widened to 64 with its sign (a number beside a long long, (long long)i): movsxd rax, eax;
// sxtw x0, w0
void widen_value() {
    if (arm64()) a64(0x93407C00);
    else emit_hex_bytes("48 63 C0");
}

// the same for the second register of an operation: movsxd rcx, ecx; sxtw x1, w1
void widen_second() {
    if (arm64()) a64(0x93407C21);
    else emit_hex_bytes("48 63 C9");
}

// the high half of the value cleared (a long long to 32 bits, (unsigned long long)u): mov eax, eax; mov w0, w0
void clear_high() {
    if (arm64()) a64(0x2A0003E0);
    else emit_hex_bytes("8B C0");
}

// a number of 64 bits (v its low word): mov rax, imm64; A64 movz and a movk for each other half that is not 0 (no
// short form takes it: number_start -1)
void emit_wide_number(unsigned v, unsigned high) {
    number_start = -1;
    if (arm64()) {
        a64(0xD2800000 | ((v & 0xFFFF) << 5));                         // movz x0, #h0
        if ((v >> 16) != 0) a64(0xF2A00000 | ((v >> 16) << 5));         // movk x0, #h1, lsl 16
        if ((high & 0xFFFF) != 0) a64(0xF2C00000 | ((high & 0xFFFF) << 5));     // movk x0, #h2, lsl 32
        if ((high >> 16) != 0) a64(0xF2E00000 | ((high >> 16) << 5));   // movk x0, #h3, lsl 48
        return;
    }
    emit_hex_bytes("48 B8");
    emit_u32(v);
    emit_u32(high);
}

// mov eax, v (Thumb: movs r0 or a word); 0 is xor eax, eax (2 bytes instead of 5: no flags are read behind a number)
void emit_number(unsigned v) {
    number_start = code_length;
    if (wasm()) {
        wasm_const((int)v);
        emit_hex_bytes("21 01");                  // local.set $a
    } else if (arm64()) a64_number_to(0, v);
    else if (riscv()) rv_number_to(RV_A0, v);
    else if (xtensa()) xtensa_number_to(2, v);
    else if (thumb_code()) thumb_number_to(0, v);
    else if (v == 0) emit_hex_bytes("33 C0");     // xor eax, eax
    else {
        emit_byte(0xB8);
        emit_u32(v);
    }
    number_end = code_length;
    number_value = v;
}

// the value (eax) onto the stack
void emit_push() {
    if (wasm()) {
        wasm_move_sp(-4);
        emit_hex_bytes("23 00 20 01 36 02 00");     // i32.store [$sp], $a
        return;
    }
    if (arm64()) {
        a64_push();
        return;
    }
    if (riscv()) {
        rv_addi(RV_SP, RV_SP, -4);
        rv_sw(RV_A0, RV_SP, 0);         // sw a0, 0(sp)
        return;
    }
    if (xtensa()) {
        emit_hex_bytes("12 C1 FC 29 01");         // addi a1, a1, -4; s32i.n a2, a1, 0
        return;
    }
    if (thumb_code()) {
        thumb(0xB401);              // push {r0}
        return;
    }
    emit_hex_bytes("50");                 // push eax
}

// a value as a condition
void emit_test() {
    if (!intel()) return;
    emit_hex_bytes("85 C0");              // test eax, eax
}

// mov eax, the address of the variable of symbol s
void emit_address(int s) {
    if (wasm()) {
        emit_byte(0x41);                          // i32.const the address
        wasm_fixup(FX_SYM, s);
        emit_hex_bytes("21 01");
        return;
    }
    if (arm64()) {
        a64_pointer(0, FX_SYM, s);
        return;
    }
    if (riscv()) {
        rv_data(RV_A0, FX_SYM, s);
        return;
    }
    if (xtensa()) {
        xtensa_literal(2, FX_SYM, s, 0);
        return;
    }
    if (thumb_code()) {
        thumb_literal(0, FX_SYM, s, 0);
        return;
    }
    if (x64()) x64_rip("8D 05", FX_SYM, s);       // lea eax, [rip + s]
    else emit_mem_global("B8", s);
}

// load (store 0) or store the global variable s
void emit_global(int s, int store) {
    if (wasm()) {
        emit_byte(0x41);
        wasm_fixup(FX_SYM, s);
        if (store) emit_hex_bytes("20 01 36 02 00");     // i32.store
        else emit_hex_bytes("28 02 00 21 01");      // i32.load
        return;
    }
    if (arm64()) {
        a64_global(s, store);
        return;
    }
    if (riscv()) {
        rv_data(RV_A1, FX_SYM, s);
        if (store) rv_sw(RV_A0, RV_A1, 0);
        else rv_lw(RV_A0, RV_A1, 0);
        return;
    }
    if (xtensa()) {
        xtensa_literal(3, FX_SYM, s, 0);
        emit_byte(0x28 + store);                  // l32i.n / s32i.n a2, a3, 0
        emit_byte(0x03);
        return;
    }
    if (thumb_code()) {
        thumb_literal(1, FX_SYM, s, 0);
        if (store) thumb(0x6008);   // str r0, [r1]
        else thumb(0x6808);         // ldr r0, [r1]
        return;
    }
    if (x64()) {
        rex_w();
        if (store) x64_rip("89 05", FX_SYM, s);  // mov [rip + g], eax
        else x64_rip("8B 05", FX_SYM, s);        // mov eax, [rip + g]
        return;
    }
    if (store) emit_mem_global("A3", s);     // mov [g], eax
    else emit_mem_global("A1", s);           // mov eax, [g]
}

// the local or parameter at off in the frame (a parameter above the saved frame pointer and the return address, a
// local below it) into eax, or eax into it
void emit_load_local(int off) {
    if (wasm()) {
        emit_hex_bytes("20 04 28 02");             // local.get $fp; i32.load offset
        wasm_uleb((unsigned)thumb_place(off));
        emit_hex_bytes("21 01");
        return;
    }
    if (arm64()) {
        a64_frame_access(0, off);
        return;
    }
    if (riscv()) {
        rv_frame_access(0, off);
        return;
    }
    if (xtensa()) {
        xtensa_frame_access(0, off);
        return;
    }
    if (thumb_code()) {
        thumb_frame_access(0, off);
        return;
    }
    rex_w();
    emit_mem_ebp("8B", off);                // mov eax, [ebp+off]
}

void emit_store_local(int off) {
    if (wasm()) {
        emit_hex_bytes("20 04 20 01 36 02");       // local.get $fp; local.get $a; i32.store offset
        wasm_uleb((unsigned)thumb_place(off));
        return;
    }
    if (arm64()) {
        a64_frame_access(1, off);
        return;
    }
    if (riscv()) {
        rv_frame_access(1, off);
        return;
    }
    if (xtensa()) {
        xtensa_frame_access(1, off);
        return;
    }
    if (thumb_code()) {
        thumb_frame_access(1, off);
        return;
    }
    rex_w();
    emit_mem_ebp("89", off);                // mov [ebp+off], eax
}

// the address of the string number n of the program into eax (the file puts the strings behind the data)
void emit_string_address(int n) {
    if (wasm()) {
        emit_byte(0x41);
        wasm_fixup(FX_STR, n);
        emit_hex_bytes("21 01");
        return;
    }
    if (arm64()) {
        a64_pointer(0, FX_STR, n);
        return;
    }
    if (riscv()) {
        rv_data(RV_A0, FX_STR, n);
        return;
    }
    if (xtensa()) {
        xtensa_literal(2, FX_STR, n, 0);
        return;
    }
    if (thumb_code()) {
        thumb_literal(0, FX_STR, n, 0);
        return;
    }
    if (x64()) {
        x64_rip("8D 05", FX_STR, n);        // lea eax, [rip + the string]
        return;
    }
    emit_hex_bytes("B8");                   // mov eax, the address of the string
    emit_fixup(FX_STR, n);
}

// -x, ~x, !x (1 or 0), x + 1, x - 1 of the value
void emit_negate() {
    if (wasm()) {
        emit_hex_bytes("41 00 20 01 6B 21 01");     // $a = 0 - $a
        return;
    }
    if (arm64()) {
        a64w(0x4B0003E0);          // neg w0, w0
        return;
    }
    if (riscv()) {
        rv_op(0x20, 0, RV_A0, RV_ZERO, RV_A0);     // neg a0, a0
        return;
    }
    if (xtensa()) {
        emit_hex_bytes("20 20 60");               // neg a2, a2
        return;
    }
    if (thumb_code()) {
        thumb(0x4240);              // rsbs r0, r0, #0
        return;
    }
    rex_w();
    emit_hex_bytes("F7 D8");                // neg eax
}

void emit_invert() {
    if (wasm()) {
        emit_hex_bytes("20 01 41 7F 73 21 01");     // $a = $a ^ -1
        return;
    }
    if (arm64()) {
        a64w(0x2A2003E0);          // mvn w0, w0
        return;
    }
    if (riscv()) {
        rv_i(-1, RV_A0, 4, RV_A0, 0x13);          // not a0, a0 (xori -1)
        return;
    }
    if (xtensa()) {
        emit_hex_bytes("7C F3 30 22 30");         // movi.n a3, -1; xor a2, a2, a3
        return;
    }
    if (thumb_code()) {
        thumb(0x43C0);              // mvns r0, r0
        return;
    }
    rex_w();
    emit_hex_bytes("F7 D0");                // not eax
}

void emit_logical_not() {
    if (wasm()) {
        emit_hex_bytes("20 01 45 21 01");           // $a = $a == 0
        return;
    }
    if (arm64()) {
        a64(0x7100001F);           // cmp w0, #0
        a64(0x1A9F17E0);           // cset w0, eq
        return;
    }
    if (riscv()) {
        rv_i(1, RV_A0, 3, RV_A0, 0x13);           // seqz a0, a0 (sltiu 1)
        return;
    }
    if (xtensa()) {
        emit_hex_bytes("0C 13 16 12 00");         // movi.n a3, 1; beqz a2, over the next
        emit_hex_bytes("0C 03 2D 03");            // movi.n a3, 0; mov.n a2, a3
        return;
    }
    if (thumb_code()) {
        thumb(0x2101);              // movs r1, #1
        thumb(0x2800);              // cmp r0, #0
        thumb(0xD000);              // beq over the next
        thumb(0x2100);              // movs r1, #0
        thumb(0x0008);              // movs r0, r1
        return;
    }
    emit_test();
    emit_hex_bytes("0F 94 C0 0F B6 C0");    // sete al; movzx eax, al
}

void emit_increment() {
    if (wasm()) {
        emit_hex_bytes("20 01 41 01 6A 21 01");
        return;
    }
    if (arm64()) {
        a64w(0x11000400);          // add w0, w0, #1
        return;
    }
    if (riscv()) {
        rv_addi(RV_A0, RV_A0, 1);
        return;
    }
    if (xtensa()) {
        emit_hex_bytes("1B 22");                  // addi.n a2, a2, 1
        return;
    }
    if (thumb_code()) {
        thumb(0x3001);              // adds r0, #1
        return;
    }
    rex_w();
    emit_hex_bytes("83 C0 01");             // add eax, 1
}

void emit_decrement() {
    if (wasm()) {
        emit_hex_bytes("20 01 41 01 6B 21 01");
        return;
    }
    if (arm64()) {
        a64w(0x51000400);          // sub w0, w0, #1
        return;
    }
    if (riscv()) {
        rv_addi(RV_A0, RV_A0, -1);
        return;
    }
    if (xtensa()) {
        emit_hex_bytes("0B 22");                  // addi.n a2, a2, -1
        return;
    }
    if (thumb_code()) {
        thumb(0x3801);              // subs r0, #1
        return;
    }
    rex_w();
    emit_hex_bytes("83 E8 01");             // sub eax, 1
}

// the division of eax by ecx (a long long: rax by rcx)
void emit_div(int sign) {
    if (wide && sign) emit_hex_bytes("48 99 48 F7 F9");   // cqo; idiv rcx
    else if (wide) emit_hex_bytes("33 D2 48 F7 F1");      // xor edx, edx; div rcx
    else if (sign) emit_hex_bytes("8B D0 C1 FA 1F F7 F9");    // mov edx, eax; sar edx, 31; idiv ecx
    else emit_hex_bytes("33 D2 F7 F1");                   // xor edx, edx; div ecx
}

// eax <c> ecx into eax for the operator character c: + - * / % & | ^, < for <<, > for >> (sign: of signed numbers)
void emit_operator(int c, int sign) {
    if (wasm()) {
        wasm_operate(wasm_op(c, sign), 1, 0);
        return;
    }
    if (arm64()) {
        a64_operator(c, sign);
        return;
    }
    if (riscv()) {
        rv_operator(c, sign);
        return;
    }
    if (xtensa()) {
        xtensa_operator(c, sign);
        return;
    }
    if (thumb_code()) {
        thumb_operator(c, sign);
        return;
    }
    // a long long: each with REX.W (rax, rcx); the division has its own
    if (c != '/' && c != '%') rex_w();
    switch (c) {
    case '+': emit_hex_bytes("03 C1"); break;             // add eax, ecx
    case '-': emit_hex_bytes("2B C1"); break;             // sub eax, ecx
    case '*': emit_hex_bytes("0F AF C1"); break;          // imul eax, ecx
    case '/': emit_div(sign); break;
    case '%':
        emit_div(sign);
        rex_w();
        emit_hex_bytes("8B C2");                          // mov eax, edx (the rest)
        break;
    case '&': emit_hex_bytes("23 C1"); break;             // and eax, ecx
    case '|': emit_hex_bytes("0B C1"); break;             // or eax, ecx
    case '^': emit_hex_bytes("33 C1"); break;             // xor eax, ecx
    case '<': emit_hex_bytes("D3 E0"); break;             // shl eax, cl
    default:
        if (sign) emit_hex_bytes("D3 F8");                // sar eax, cl
        else emit_hex_bytes("D3 E8");                     // shr eax, cl
    }
}

// set<cc> al; movzx eax, al: the flags of a cmp as 1 or 0 in eax (cc: the second byte of set<cc>)
void emit_set_cc(int cc) {
    emit_byte(0x0F);
    emit_byte(cc);
    emit_hex_bytes("C0 0F B6 C0");        // set<cc> al; movzx eax, al
    compare_end = code_length;
    compare_cc = cc;
}

// eax <c> v for a number v on the right: + - & | ^ (the short forms of eax: 8 bits, else 05/0D/25/2D/35 with 32),
// << and >> (shl, sar, shr eax, v), * (imul eax, eax, v). / and % need a register: emit_operator.
void emit_operator_number(int c, int sign, unsigned v) {
    if (wasm()) {
        wasm_operate(wasm_op(c, sign), 0, v);
        return;
    }
    if (arm64()) {
        a64_operator_number(c, sign, v);
        return;
    }
    if (riscv()) {
        rv_operator_number(c, sign, v);
        return;
    }
    if (xtensa()) {
        xtensa_operator_number(c, sign, v);
        return;
    }
    if (thumb_code()) {
        thumb_operator_number(c, sign, v);
        return;
    }
    int n = (int)v, small = n >= -128 && n <= 127;
    // a long long: each with REX.W, the number widened with its sign by the processor
    rex_w();
    if (c == '<' || c == '>') {
        emit_byte(0xC1);
        if (c == '<') emit_byte(0xE0);                    // shl eax, n
        else if (sign) emit_byte(0xF8);                   // sar eax, n
        else emit_byte(0xE8);                             // shr eax, n
        // (the processor takes the count mod 32, as with cl; a long long mod 64)
        if (wide) emit_byte(n & 63);
        else emit_byte(n & 31);
        return;
    }
    if (c == '*') {
        if (small) {
            emit_hex_bytes("6B C0");                      // imul eax, eax, n8
            emit_byte(n & 255);
        } else {
            emit_hex_bytes("69 C0");                      // imul eax, eax, n32
            emit_u32(v);
        }
        return;
    }
    // the operation in the reg field: add 0, or 1, and 4, sub 5, xor 6
    int reg = 0;
    if (c == '|') reg = 1;
    else if (c == '&') reg = 4;
    else if (c == '-') reg = 5;
    else if (c == '^') reg = 6;
    if (small) {
        emit_byte(0x83);                                  // <op> eax, n8
        emit_byte(0xC0 + 8 * reg);
        emit_byte(n & 255);
    } else {
        emit_byte(0x05 + 8 * reg);                        // <op> eax, n32
        emit_u32(v);
    }
}

// eax / v or eax % v (c) for a number v on the right. A power of 2 needs no division: unsigned shr and and; signed
// the same after a bias of 2^k - 1 for a negative eax (C rounds towards 0: -7 / 2 is -3). Any other number goes
// into ecx directly (mov ecx, v), then the division as in emit_operator.
void emit_divide_number(int c, int sign, unsigned v) {
    if (wasm()) {
        wasm_operate(wasm_op(c, sign), 0, v);
        return;
    }
    if (arm64()) {
        a64_number_to(1, v);       // sdiv and udiv are fast: the number into w1
        if (wide) a64(0x93407C21);                                      // sxtw x1, w1
        a64_operator(c, sign);
        return;
    }
    if (riscv()) {
        // div, divu, rem, remu are fast: the number into a1
        rv_number_to(RV_A1, v);
        rv_operator(c, sign);
        return;
    }
    if (wide) {
        // a long long: the number into rcx with its sign (mov rcx, imm32), the division of emit_operator
        emit_hex_bytes("48 C7 C1");
        emit_u32(v);
        emit_operator(c, sign);
        return;
    }
    int k = 0;
    while (k < 31 && (1 << k) != (int)v) k++;
    int power = v != 0 && (v & (v - 1)) == 0 && (!sign || (int)v > 0);
    if (xtensa()) {
        // quos, quou, rems, remu are fast: the number into a3
        xtensa_number_to(3, v);
        xtensa_operator(c, sign);
        return;
    }
    if (thumb_code()) {
        thumb_divide_number(c, sign, v, k, power);
        return;
    }
    if (power && k == 0) {
        if (c == '%') emit_hex_bytes("33 C0");            // x % 1: xor eax, eax (x / 1: nothing)
    } else if (power && !sign) {
        if (c == '/') {
            emit_hex_bytes("C1 E8");                      // shr eax, k
            emit_byte(k);
        } else emit_operator_number('&', 0, v - 1);       // and eax, 2^k - 1
    } else if (power) {
        // the bias: edx = eax < 0 ? 2^k - 1 : 0
        emit_hex_bytes("8B D0 C1 FA 1F C1 EA");           // mov edx, eax; sar edx, 31; shr edx, 32 - k
        emit_byte(32 - k);
        emit_hex_bytes("03 C2");                          // add eax, edx
        if (c == '/') {
            emit_hex_bytes("C1 F8");                      // sar eax, k
            emit_byte(k);
        } else {
            emit_operator_number('&', 0, v - 1);          // and eax, 2^k - 1
            emit_hex_bytes("2B C2");                      // sub eax, edx
        }
    } else {
        emit_byte(0xB9);                                  // mov ecx, v
        emit_u32(v);
        emit_div(sign);
        if (c == '%') emit_hex_bytes("8B C2");            // mov eax, edx
    }
}

// the comparison of eax and ecx: 1 or 0 into eax by the condition code cc
void emit_compare(int cc) {
    if (wasm()) {
        wasm_compare(cc, 1, 0);
        return;
    }
    if (arm64()) {
        a64w(0x6B01001F);          // cmp w0, w1
        a64_cset(cc);
        return;
    }
    if (riscv()) {
        rv_compare(cc);
        return;
    }
    if (xtensa()) {
        xtensa_compare(cc);
        return;
    }
    if (thumb_code()) {
        thumb_compare(cc, 0x4288);  // cmp r0, r1
        return;
    }
    rex_w();
    emit_hex_bytes("3B C1");              // cmp eax, ecx
    emit_set_cc(cc);
}

// the comparison of eax and the number v: cmp eax, v (8 bits from -128 to 127, else 32), then as emit_compare
void emit_compare_number(int cc, unsigned v) {
    if (wasm()) {
        wasm_compare(cc, 0, v);
        return;
    }
    if (arm64()) {
        a64_compare_number(cc, v);
        return;
    }
    if (riscv()) {
        rv_number_to(RV_A1, v);
        rv_compare(cc);
        return;
    }
    int n = (int)v;
    if (xtensa()) {
        xtensa_number_to(3, v);
        xtensa_compare(cc);
        return;
    }
    if (thumb_code()) {
        if (n >= 0 && n <= 255) thumb_compare(cc, 0x2800 + n);     // cmp r0, #n
        else {
            thumb_number_to(1, v);
            thumb_compare(cc, 0x4288);                              // cmp r0, r1
        }
        return;
    }
    rex_w();
    if (n >= -128 && n <= 127) {
        emit_hex_bytes("83 F8");          // cmp eax, v8
        emit_byte(n & 255);
    } else {
        emit_byte(0x3D);                  // cmp eax, v32
        emit_u32(v);
    }
    emit_set_cc(cc);
}

// The condition just read (its value in eax): a jump to label lab if it is 0. Is it a comparison with nothing behind
// it (no other code, no label), the jump goes by the flags of its cmp: j<not cc> (0F 80 + (cc - 0x90) xor 1) instead
// of set<cc>, movzx, test, jz; the 6 bytes of set<cc> and movzx are taken back.
void emit_jump_unless(int lab) {
    if (wasm()) {
        wasm_jump_unless(lab);
        return;
    }
    if (arm64()) {
        a64_jump_unless(lab);
        return;
    }
    if (riscv()) {
        rv_jump_unless(lab);
        return;
    }
    if (xtensa()) {
        xtensa_jump_unless(lab);
        return;
    }
    if (thumb_code()) {
        thumb_jump_unless(lab);
        return;
    }
    if (compare_end == code_length && label_last <= code_length - 8) {
        code_length -= 6;
        emit_byte(0x0F);
        emit_byte(0x80 + ((compare_cc - 0x90) ^ 1));   // j<not cc>
        emit_fixup(FX_LABEL, lab);
    } else {
        emit_test();
        emit_jump(JUMP_ZERO, lab);
    }
    compare_end = -1;
}

// add esp, n: the arguments off the stack; up to 127 with 8 bits (x64: add rsp)
void emit_add_esp(int n) {
    if (x64()) emit_byte(0x48);
    if (n <= 127) {
        emit_hex_bytes("83 C4");          // add esp, n8
        emit_byte(n);
    } else {
        emit_hex_bytes("81 C4");          // add esp, n32
        emit_u32((unsigned)n);
    }
}

// An element behind a pointer: the pointer is on the stack, the index in eax; size an access_size (1 a char, 2 and 3
// an unsigned short and a short, 4 an int, 8 a long long).
void emit_element_load(int size) {
    if (wasm()) {
        wasm_element_load(size);
        return;
    }
    if (arm64()) {
        a64_element_load(size);
        return;
    }
    if (riscv()) {
        rv_element_load(size);
        return;
    }
    if (xtensa()) {
        xtensa_element_load(size);
        return;
    }
    if (thumb_code()) {
        thumb_element_load(size);
        return;
    }
    emit_right_operand();
    if (x64()) emit_hex_bytes("48 63 C9");                // movsxd rcx, ecx (an index below 0 stays below 0)
    if (size == 1) emit_hex_bytes("0F B6 04 08");         // movzx eax, byte [eax+ecx]
    else if (size == 2) emit_hex_bytes("0F B7 04 48");    // movzx eax, word [eax+ecx*2]
    else if (size == 3) emit_hex_bytes("0F BF 04 48");    // movsx eax, word [eax+ecx*2]
    else if (size == 8) emit_hex_bytes("48 8B 04 C8");    // mov rax, [rax+rcx*8] (a long long)
    else emit_hex_bytes("8B 04 88");                      // mov eax, [eax+ecx*4]
}

// p[i] += e: [esp] = index, [esp+4] = pointer (they stay); the element into eax
void emit_element_peek(int size) {
    if (wasm()) {
        wasm_element_peek(size);
        return;
    }
    if (arm64()) {
        a64_element_peek(size);
        return;
    }
    if (riscv()) {
        rv_element_peek(size);
        return;
    }
    if (xtensa()) {
        xtensa_element_peek(size);
        return;
    }
    if (thumb_code()) {
        thumb_element_peek(size);
        return;
    }
    if (x64()) emit_hex_bytes("48 63 0C 24 8B 54 24 08"); // movsxd rcx, [rsp]; mov edx, [rsp+8]
    else emit_hex_bytes("8B 0C 24 8B 54 24 04");          // mov ecx, [esp]; mov edx, [esp+4]
    if (size == 1) emit_hex_bytes("0F B6 04 0A");         // movzx eax, byte [edx+ecx]
    else if (size == 2) emit_hex_bytes("0F B7 04 4A");    // movzx eax, word [edx+ecx*2]
    else if (size == 3) emit_hex_bytes("0F BF 04 4A");    // movsx eax, word [edx+ecx*2]
    else if (size == 8) emit_hex_bytes("48 8B 04 CA");    // mov rax, [rdx+rcx*8]
    else emit_hex_bytes("8B 04 8A");                      // mov eax, [edx+ecx*4]
}

// p[i] = e: the value in eax into the element; the index and the pointer from the stack
void emit_element_store(int size) {
    if (wasm()) {
        wasm_element_store(size);
        return;
    }
    if (arm64()) {
        a64_element_store(size);
        return;
    }
    if (riscv()) {
        rv_element_store(size);
        return;
    }
    if (xtensa()) {
        xtensa_element_store(size);
        return;
    }
    if (thumb_code()) {
        thumb_element_store(size);
        return;
    }
    emit_hex_bytes("59 5A");                              // pop ecx (index); pop edx (pointer)
    if (x64()) emit_hex_bytes("48 63 C9");                // movsxd rcx, ecx
    if (size == 1) emit_hex_bytes("88 04 0A");            // mov byte [edx+ecx], al
    else if (size == 2 || size == 3) emit_hex_bytes("66 89 04 4A");   // mov word [edx+ecx*2], ax
    else if (size == 8) emit_hex_bytes("48 89 04 CA");    // mov [rdx+rcx*8], rax
    else emit_hex_bytes("89 04 8A");                      // mov [edx+ecx*4], eax
}

// A call of function s of the libc on Linux, its n arguments on the stack (the first one deepest), cdecl as the
// libc of i386 wants it: the first argument at the lowest address and esp a multiple of 16 at the call (its functions
// may keep SSE values on the stack). ebx keeps esp (the libc gives it back unchanged; the code of cBelle uses it
// nowhere else); the arguments are copied in their order below an aligned esp, call [the slot of s], then esp back
// and the arguments off; the value in eax.
void elf_call(int s, int n) {
    emit_hex_bytes("8B DC");                      // mov ebx, esp
    if (n > 0 && 4 * n <= 127) {
        emit_hex_bytes("83 EC");                  // sub esp, 4n (8 bits)
        emit_byte(4 * n);
    } else if (n > 0) {
        emit_hex_bytes("81 EC");                  // sub esp, 4n (32 bits)
        emit_u32((unsigned)(4 * n));
    }
    emit_hex_bytes("83 E4 F0");                   // and esp, -16
    for (int i = 0; i < n; i++) {
        int from = 4 * (n - 1 - i);
        if (from <= 127) {
            emit_hex_bytes("8B 43");              // mov eax, [ebx + from]
            emit_byte(from);
        } else {
            emit_hex_bytes("8B 83");
            emit_u32((unsigned)from);
        }
        emit_mem_esp("89", 0, 4 * i);             // mov [esp + 4i], eax
    }
    emit_hex_bytes("FF 15");                      // call [the slot of s]
    emit_fixup(FX_EXT, s);
    emit_hex_bytes("8B E3");                      // mov esp, ebx
    if (n > 0) emit_add_esp(4 * n);
}

// a call of function s, its n arguments on the stack (the first one deepest); its value in eax.
// A function of a DLL wants its first argument at the lowest address, but the arguments are pushed from left to
// right: they are turned round in place first, then call [f]. A stdcall function takes them off itself; after a
// cdecl one the caller does it (add esp, 4n). A function of the program: call rel32, then add esp, 4n.
void emit_call(int s, int n) {
    if (wasm()) {
        wasm_call(s, n);
        return;
    }
    if (arm64()) {
        a64_call(s, n);
        return;
    }
    if (riscv()) {
        rv_call(s, n);
        return;
    }
    if (xtensa()) {
        xtensa_call(s, n);
        return;
    }
    if (thumb_code()) {
        thumb_call(s, n);
        return;
    }
    if ((elf64() || macos()) && syms[s].kind == SK_EXTERN) {
        sysv_call(s, n);
        return;
    }
    if (x64() && syms[s].kind == SK_EXTERN) {
        x64_call(s, n);
        return;
    }
    if (elf() && syms[s].kind == SK_EXTERN) {
        elf_call(s, n);
        return;
    }
    if (syms[s].kind == SK_EXTERN) {
        for (int i = 0; i < n / 2; i++) {
            // swap [esp+a] and [esp+b], from the outside in
            int a = 4 * i, b = 4 * (n - 1 - i);
            emit_mem_esp("8B", 0, a);    // mov eax, [esp+a]
            emit_mem_esp("8B", 1, b);    // mov ecx, [esp+b]
            emit_mem_esp("89", 1, a);    // mov [esp+a], ecx
            emit_mem_esp("89", 0, b);    // mov [esp+b], eax
        }
        emit_hex_bytes("FF 15");              // call [function]
        emit_fixup(FX_EXT, s);
        if (syms[s].is_cdecl && n > 0) emit_add_esp(4 * n);
    } else {
        emit_hex_bytes("E8");                 // call function
        emit_fixup(FX_FUNC, s);
        if (n > 0 && x64()) emit_add_esp(8 * n);
        else if (n > 0) emit_add_esp(4 * n);
    }
}

// a function of the program uses the table of WebAssembly (call_indirect): the module gets it
int wasm_table = 0;

// the address of function s of the program (its value as a pointer to a function) into eax. WebAssembly: its place in
// the table of the module (that of the function + 1; 0 stays NULL); macOS on Apple Silicon: its offset to x28; Thumb:
// with the bit of Thumb
void emit_func_address(int s) {
    if (wasm()) {
        wasm_table = 1;
        emit_byte(0x41);                            // i32.const its place in the table
        wasm_fixup(FX_FADDR, s);
        emit_hex_bytes("21 01");
    } else if (arm64()) a64_pointer(0, FX_FADDR, s);
    else if (riscv()) rv_data(RV_A0, FX_FADDR, s);
    else if (xtensa()) xtensa_literal(2, FX_FADDR, s, 0);
    else if (thumb_code()) thumb_literal(0, FX_FADDR, s, 0);
    else if (x64()) {
        emit_hex_bytes("8D 05");                    // lea eax, [rip + the function] (the program lies below 4 GB)
        emit_fixup(FX_FUNC, s);
    } else {
        emit_byte(0xB8);                            // mov eax, the address of the function
        emit_fixup(FX_FADDR, s);
    }
}

// a call through a pointer to a function: the pointer on the stack below the n arguments (each on the stack, the
// first one deepest, as for any call of a function of the program); its value in eax, the arguments and the pointer
// off the stack
void emit_call_pointer(int n) {
    if (wasm()) {
        emit_hex_bytes("23 00 28 02");              // global.get $sp; i32.load (the pointer, its place in the table)
        wasm_uleb((unsigned)(4 * n));
        emit_hex_bytes("11 00 00 21 01");           // call_indirect (type 0: () -> i32, table 0); local.set $a
        wasm_move_sp(4 * n + 4);
    } else if (arm64()) {
        a64(0xB94003F0 | ((unsigned)(4 * n) << 10));                    // ldr w16, [sp, #16 n]
        if (based()) a64(0x8B304390);                                   // add x16, x28, w16, uxtw
        a64(0xD63F0200);                                                // blr x16
        a64_move_sp(0, 16 * n + 16);
    } else if (riscv()) {
        rv_lw(RV_T0, RV_SP, 4 * n);
        rv_i(0, RV_T0, 0, RV_RA, 0x67);             // jalr ra, 0(t0)
        rv_move_sp(0, 4 * n + 4);
    } else if (xtensa()) {
        emit_byte(0x82);                            // l32i a8, a1, 4 n
        emit_byte(0x21);
        emit_byte(n);
        emit_hex_bytes("C0 08 00");                 // callx0 a8
        xtensa_move_sp(0, 4 * n + 4);
    } else if (thumb_code()) {
        thumb(0x9C00 + n);                          // ldr r4, [sp, #4 n]
        thumb(0x47A0);                              // blx r4
        thumb_move_sp(0, 4 * n + 4);
    } else {
        int step = 4;
        if (x64()) step = 8;
        emit_mem_esp("8B", 0, step * n);            // mov eax, [esp + the arguments] (x64: the low half of rax)
        emit_hex_bytes("FF D0");                    // call eax (x64: rax)
        emit_add_esp(step * n + step);
    }
}

// struct_copy: the source (eax) and the target (the second register) on by inc bytes
void struct_copy_step(int inc) {
    if (arm64()) {
        a64(0x91000000 | ((unsigned)inc << 10));                        // add x0, x0, #inc
        a64(0x91000021 | ((unsigned)inc << 10));                        // add x1, x1, #inc
    } else if (riscv()) {
        rv_addi(RV_A0, RV_A0, inc);
        rv_addi(RV_A1, RV_A1, inc);
    } else if (xtensa()) {
        emit_hex_bytes("22 C2");                    // addi a2, a2, inc
        emit_byte(inc);
        emit_hex_bytes("32 C3");                    // addi a3, a3, inc
        emit_byte(inc);
    } else {
        thumb(0x3000 + inc);                        // adds r0, #inc
        thumb(0x3100 + inc);                        // adds r1, #inc
    }
}

// struct_copy: the u bytes (1, 2, 4) at k from the source to the target
void struct_copy_unit(int k, int u) {
    unsigned w = (unsigned)k;
    if (wasm()) {
        emit_hex_bytes("23 00 28 02 00 20 01");     // global.get $sp; i32.load (the target); local.get $a
        if (u == 4) emit_hex_bytes("28 02");        // i32.load offset k
        else if (u == 2) emit_hex_bytes("2F 01");   // i32.load16_u
        else emit_hex_bytes("2D 00");               // i32.load8_u
        wasm_uleb(w);
        if (u == 4) emit_hex_bytes("36 02");        // i32.store offset k
        else if (u == 2) emit_hex_bytes("3B 01");   // i32.store16
        else emit_hex_bytes("3A 00");               // i32.store8
        wasm_uleb(w);
    } else if (arm64()) {
        // ldr w2, [x0, #k]; str w2, [x1, #k] (ldrh/strh, ldrb/strb)
        if (u == 4) {
            a64(0xB9400002 | ((w / 4) << 10));
            a64(0xB9000022 | ((w / 4) << 10));
        } else if (u == 2) {
            a64(0x79400002 | ((w / 2) << 10));
            a64(0x79000022 | ((w / 2) << 10));
        } else {
            a64(0x39400002 | (w << 10));
            a64(0x39000022 | (w << 10));
        }
    } else if (riscv()) {
        // lw a2, k(a0); sw a2, k(a1) (lhu/sh, lbu/sb)
        int lf = 2, sf = 2;
        if (u == 2) {
            lf = 5;
            sf = 1;
        } else if (u == 1) {
            lf = 4;
            sf = 0;
        }
        rv_i(k, RV_A0, lf, RV_A2, 0x03);
        rv_s(k, RV_A2, RV_A1, sf);
    } else if (xtensa()) {
        // l32i a4, a2, k; s32i a4, a3, k (l16ui/s16i, l8ui/s8i)
        int r = 2, sr = 6, d = 4;
        if (u == 2) {
            r = 1;
            sr = 5;
            d = 2;
        } else if (u == 1) {
            r = 0;
            sr = 4;
            d = 1;
        }
        emit_byte(0x42);
        emit_byte(r * 16 + 2);
        emit_byte(k / d);
        emit_byte(0x42);
        emit_byte(sr * 16 + 3);
        emit_byte(k / d);
    } else if (thumb_code()) {
        // ldr r2, [r0, #k]; str r2, [r1, #k] (ldrh/strh, ldrb/strb)
        if (u == 4) {
            thumb(0x6802 + (k / 4) * 64);
            thumb(0x600A + (k / 4) * 64);
        } else if (u == 2) {
            thumb(0x8802 + (k / 2) * 64);
            thumb(0x800A + (k / 2) * 64);
        } else {
            thumb(0x7802 + k * 64);
            thumb(0x700A + k * 64);
        }
    } else {
        // mov edx, [eax + k]; mov [ecx + k], edx (x64: rax, rcx; a word of 2: 66, a byte: 8A / 88)
        const char *load = "8B", *store = "89";
        if (u == 2) emit_byte(0x66);
        if (u == 1) {
            load = "8A";
            store = "88";
        }
        emit_hex_bytes(load);
        if (k <= 127) {
            emit_byte(0x50);
            emit_byte(k);
        } else {
            emit_byte(0x90);
            emit_u32(w);
        }
        if (u == 2) emit_byte(0x66);
        emit_hex_bytes(store);
        if (k <= 127) {
            emit_byte(0x51);
            emit_byte(k);
        } else {
            emit_byte(0x91);
            emit_u32(w);
        }
    }
}

// A struct as a value (B6): struct n from the address in eax to the address on the stack (taken off it), in units of
// its alignment (a struct of chars or shorts may lie on an odd place), without a loop; the address of the target in
// the second register (ecx, x1, r1, a1, a3; WebAssembly: it stays on the stack until the end)
void emit_struct_copy(int n) {
    int size = sdefs[n].size, u = sdefs[n].align;
    if (u > 4) u = 4;
    int lim = 120;
    if (wasm() || intel() || arm64()) lim = 1 << 30;
    else if (thumb_code()) lim = 31 * u;
    if (arm64()) {
        a64_pop(1);
        if (based()) {
            a64(0x8B204380);                        // add x0, x28, w0, uxtw
            a64(0x8B214381);                        // add x1, x28, w1, uxtw
        }
    } else if (riscv()) {
        rv_lw(RV_A1, RV_SP, 0);
        rv_addi(RV_SP, RV_SP, 4);
    } else if (xtensa()) {
        emit_hex_bytes("38 01");                    // l32i.n a3, a1, 0
        xtensa_move_sp(0, 4);
    } else if (thumb_code()) thumb(0xBC02);         // pop {r1}
    else if (!wasm()) emit_byte(0x59);              // pop ecx (x64: rcx)
    int b = 0;
    for (int k = 0; k < size; k += u) {
        if (k - b > lim) {
            struct_copy_step(k - b);
            b = k;
        }
        struct_copy_unit(k - b, u);
    }
    if (wasm()) wasm_move_sp(4);
}

// the frame of a function: the place of the size in sub esp, and its form: 1 sub esp, n8; 0 sub esp, n32; -1 no sub
// (no locals)
int frame_at = 0, frame_short = 0;

// the bytes of slots locals of 4 bytes; x64: a multiple of 8 (each push has 8 bytes, rsp stays a multiple of 8)
int frame_bytes(int slots) {
    if (x64()) return (4 * slots + 7) / 8 * 8;
    return 4 * slots;
}

// push ebp; mov ebp, esp; then the room for most locals at most (the real number is known at the end: patch_frame):
// none without a sub, up to 31 in 8 bits
void emit_frame(int most) {
    if (wasm()) {
        wasm_frame(most);
        return;
    }
    if (arm64()) {
        a64_frame(most);
        return;
    }
    if (riscv()) {
        rv_frame(most);
        return;
    }
    if (xtensa()) {
        xtensa_frame(most);
        return;
    }
    if (thumb_code()) {
        thumb_frame(most);
        return;
    }
    if (x64()) emit_hex_bytes("55 48 8B EC");     // push rbp; mov rbp, rsp
    else emit_hex_bytes("55 8B EC");      // push ebp; mov ebp, esp
    if (most == 0) frame_short = -1;
    else if (frame_bytes(most) <= 127) {
        if (x64()) emit_byte(0x48);
        emit_hex_bytes("83 EC 00");       // sub esp, n8 (x64: sub rsp)
        frame_short = 1;
    } else {
        if (x64()) emit_byte(0x48);
        emit_hex_bytes("81 EC");          // sub esp, n32
        emit_u32(0);
        frame_short = 0;
    }
    frame_at = code_length - 1;
    if (frame_short == 0) frame_at = code_length - 4;
}

// Windows: a frame of more than a page (a local array) is read once in each page of it, from the top down, right
// behind emit_frame: Windows gives the stack a page at a time, at the page below the last one (its guard page), as
// the __chkstk of C does. The places from the frame register (Thumb: r7, ARM64: x29, from the top of the frame).
void probe_stack(int most) {
    int bytes = 4 * most;
    if (arm64()) bytes = a64_locals();
    if (!windows() || bytes <= 4096) return;
    for (int down = 4096; down < bytes + 4096; down += 4096) {
        int d = down;
        if (d > bytes) d = bytes;
        if (intel()) emit_mem_ebp("85", -d);                    // test [ebp - d], eax
        else if (arm64()) {
            a64_number_to(17, (unsigned)(bytes - d));
            a64(0xB8716BB1);                                    // ldr w17, [x29, x17]
        } else {
            thumb_number_to(3, (unsigned)(bytes - d));
            thumb(0x58FB);                                      // ldr r3, [r7, r3]
        }
    }
}

// the 4 bytes at pos of the code become v
void patch_word(int pos, unsigned v) {
    for (int i = 0; i < 4; i++) {
        program_code[pos + i] = (int)(v & 255);
        v >>= 8;
    }
}

// the place of a local or parameter at off (of x86) in the frame as the map gives it: from ebp, on Thumb from r7 (every
// board has the frame of Thumb: Xtensa from a15, RISC-V from s0)
int frame_place(int off) {
    if (arm64()) return a64_place(off);
    if (x64()) return x64_place(off);
    if (board() || arm32_os() || wasm()) return thumb_place(off);
    return off;
}

// the size of the locals (slots of 4 bytes) into the sub esp of emit_frame (Thumb: the frame has the most)
void patch_frame(int slots) {
    if (!intel()) return;
    if (frame_short == 1) program_code[frame_at] = frame_bytes(slots);
    else if (frame_short == 0) patch_word(frame_at, (unsigned)frame_bytes(slots));
}

// The number of locals a body can have at most: the words int, unsigned, char, struct and the names of typedef in it
// (each declaration has one; not those of a cast or of sizeof(type)), the commas of its declarations between
// declarators (int a, b;), the slots of its arrays and structs (block_slots_beyond)
// and the word switch (its hidden local), from the first "{" from token k to its "}". The first pass has checked the
// braces.
int type_words_in_body(int k) {
    while (!(toks[k].kind == TK_OP && tok_is(k, "{"))) k++;
    int depth = 0, n = 0;
    int declaring = 0;      // in a declaration (a type word at the start of a statement or of the init of a for)
    int parens = 0;         // its ( ) around a comma that is not one between declarators: f(a, b)
    int two = 0;            // the declaration is of long long: 2 slots each (the word long counts 2: one to align)
    while (1) {
        if (toks[k].kind == TK_OP && tok_is(k, "{")) depth++;
        else if (toks[k].kind == TK_OP && tok_is(k, "}")) {
            depth--;
            if (depth == 0) return n;
        } else if (type_start(k) && toks[k - 1].kind == TK_OP && tok_is(k - 1, "(") && !tok_is(k - 2, "for")) {
            // a cast or sizeof(type): no local (on Thumb, Xtensa, RISC-V and ARM64 a slot more would stay in the
            // frame); on to its ")"
            while (!(toks[k].kind == TK_OP && tok_is(k, ")"))) k++;
            if (declaring) parens--;
        } else if (type_start(k) && tok_is(k - 1, "static")) {
            // a static variable is in the data, not in the frame: on to its ";"
            while (!(toks[k].kind == TK_OP && tok_is(k, ";"))) k++;
        } else if (type_start(k)) {
            n++;
            int after_op = toks[k - 1].kind == TK_OP;
            if (!declaring && after_op && (token_in(k - 1, "{ ; } ") || (tok_is(k - 1, "(") && tok_is(k - 2, "for")))) {
                declaring = 1;
                parens = 0;
                two = 0;
                n += block_slots_beyond(k);
            }
            // (a typedef of long long counts as the word long)
            int d = find_typedef(k);
            if (tok_is(k, "long") || (d >= 0 && wide_type(typedef_type[d]))) {
                n++;
                two = 1;
            }
        } else if (toks[k].kind == TK_NAME && tok_is(k, "switch")) n++;      // its hidden local
        else if (struct_returns && toks[k].kind == TK_NAME && tok_is(k + 1, "(")) {
            // a call of a function with a struct as its value: the block for it (and a slot to align)
            int f = find_sym(k);
            if (f >= 0 && is_function(f) && is_struct_val(syms[f].type)) n += sdefs[struct_of(syms[f].type)].words + 1;
        }
        else if (declaring && toks[k].kind == TK_OP) {
            if (tok_is(k, "(")) parens++;
            else if (tok_is(k, ")")) parens--;
            else if (tok_is(k, ",") && parens == 0) n += 1 + two;
            else if (tok_is(k, ";")) declaring = 0;
        }
        k++;
    }
    return n;
}

// the bytes of the arguments the function takes off itself (a __stdcall function: ret n), else 0
int ret_pop = 0;
// a function with a struct as its value (B6): the place of the caller's block for it (the last argument)
int ret_place = 8;
// the function is one Windows calls on x64: rbx back from its slot, the value with its sign in rax (1), a long long
// as it is (2)
int callback_x64 = 0;

void epilogue() {
    if (wasm()) {
        wasm_epilogue();
        return;
    }
    if (arm64()) {
        a64_epilogue();
        return;
    }
    if (riscv()) {
        rv_epilogue();
        return;
    }
    if (xtensa()) {
        xtensa_epilogue();
        return;
    }
    if (thumb_code()) {
        thumb_epilogue();
        return;
    }
    if (callback_x64) emit_hex_bytes("48 8B 5D F8");     // mov rbx, [rbp - 8]
    if (callback_x64 == 1) emit_hex_bytes("48 63 C0");   // movsxd rax, eax (2: a long long, rax whole)
    if (x64()) emit_byte(0x48);           // x64: mov rsp, rbp
    if (ret_pop > 0) {
        emit_hex_bytes("8B E5 5D C2");    // mov esp, ebp; pop ebp; ret n
        emit_byte(ret_pop & 255);
        emit_byte(ret_pop >> 8);
        return;
    }
    emit_hex_bytes("8B E5 5D C3");        // mov esp, ebp; pop ebp; ret
}

// the start of the program, in front of the functions: call main (the symbol m), then ExitProcess with its value
// (no_value: void main(), the exit code 0)
void emit_program_start(int m, int no_value) {
    if (wasm()) {
        wasm_program_start(m, no_value);
        return;
    }
    if (arm64()) {
        a64_program_start(m, no_value);
        return;
    }
    if (riscv()) {
        rv_program_start(m, no_value);
        return;
    }
    if (xtensa()) {
        xtensa_program_start(m, no_value);
        return;
    }
    if (thumb_code()) {
        thumb_program_start(m, no_value);
        return;
    }
    if (x64()) {
        x64_program_start(m, no_value);
        return;
    }
    emit_hex_bytes("E8");                 // call main
    emit_fixup(FX_FUNC, m);
    if (no_value) emit_hex_bytes("33 C0");    // xor eax, eax
    // Linux: exit of the libc with esp a multiple of 16 at the call (and esp, -16; sub esp, 12; push eax)
    if (elf()) emit_hex_bytes("83 E4 F0 83 EC 0C");
    emit_hex_bytes("50 FF 15");           // push eax; call [ExitProcess] (Linux: call [exit])
    emit_fixup(FX_EXIT, 0);
}

// ---------- the map for the debugger: lines, variables, globals (written with the code) ----------
// The map for the debugger (the format of asmonite_cc): the functions, their variables and the first instruction of
// each line, the globals.

char *map_text = 0;
int map_length = 0;
// the lines of the function that is translated and the place of their first instruction
struct map_entry {
    int line, offset;
};
struct map_entry *map_entries = 0;
int map_count = 0, map_last_line = 0;
int map_file = 0;           // the file of the function the map named last ("in N")

void map_char(int c) {
    map_text = ensure_room_byte(map_text, map_length);
    map_text[map_length] = c;
    map_length++;
}

void map_str(const char *s) {
    int i = 0;
    while (s[i] != 0) {
        map_char(s[i]);
        i++;
    }
}

void map_token(int k) {
    for (int i = 0; i < toks[k].length; i++) map_char(pool[toks[k].start + i]);
}

void map_newline() {
    map_char(13);
    map_char(10);
}

// a number with its sign
void map_int(int v) {
    if (v < 0) {
        map_char('-');
        v = -v;
    }
    map_str(decimal_text((unsigned)v));
}

// the address of place rva: 0x and 8 hex digits
void map_address(int rva) {
    const char *h = "0123456789abcdef";
    unsigned v = (unsigned)(pe_base() + rva);
    // Windows on ARM64 and x64 puts the exe where it wants: the map has the places in it (RVA), the debugger adds where
    // it is
    if ((windows() && target != TARGET_WINDOWS) || target == TARGET_MACOS_ARM64) v = (unsigned)rva;
    else if (riscv()) v = (unsigned)(rv_base() + rva);
    else if (xtensa()) v = (unsigned)(esp_iram() + rva);
    else if (pico()) v = (unsigned)(PICO_RAM + rva);
    map_str("0x");
    for (int i = 0; i < 8; i++) map_char(h[(int)((v >> (28 - 4 * i)) & 15)]);
}

// the address of place pos of the code
void map_code(int pos) {
    if (board()) map_address(pos);
    else map_address(CODE_RVA + pos);
}

// the name of type t into the map: i32, u32, pchar (an int * is shown as its address), s:name* (a pointer to a
// struct), s:name (a struct)
void map_type(int t) {
    if (has_struct(t)) {
        map_str("s:");
        map_token(sdefs[struct_of(t)].name);
        if (is_struct_ptr(t)) map_str("*");
    } else if (t == TY_PCHAR) map_str("pchar");
    else if (t == TY_U8) map_str("u8");
    else if (t == TY_I16) map_str("i16");
    else if (t == TY_U16) map_str("u16");
    else if (t == TY_I64) map_str("i64");
    else if (t == TY_U64) map_str("u64");
    else if (t == TY_U32 || is_pointer(t)) map_str("u32");
    else map_str("i32");
}

// the element of an array of type t in the map: "char", "i16", "u16", "u32", "i64", "u64", "i32", "s:name"
void map_array(int t) {
    if (has_struct(t)) {
        map_str("s:");
        map_token(sdefs[struct_of(t)].name);
    } else if (t == TY_PCHAR) map_str("char");
    else if (t == TY_PI16) map_str("i16");
    else if (t == TY_PU16) map_str("u16");
    else if (t == TY_PU32 || t >= TY_DEEP) map_str("u32");
    else if (t == TY_PI64) map_str("i64");
    else if (t == TY_PU64) map_str("u64");
    else map_str("i32");
}

// the sizes of an array behind its element in the map: "[12]", an array of more dimensions as in C, "[3][4]" (its
// sizes in dim_list from dims on, nd of them)
void map_sizes(int count, int dims, int nd) {
    if (nd < 2) {
        map_str("[");
        map_int(count);
        map_str("]");
        return;
    }
    for (int j = 0; j < nd; j++) {
        map_str("[");
        map_int(dim_list[dims + j]);
        map_str("]");
    }
}

// a statement starts in line: its first instruction for the debugger, once per line and the lines in their order
void mark_line(int line) {
    if (line <= map_last_line) return;
    map_entries = (struct map_entry *)ensure_room((char *)map_entries, map_count, sizeof(struct map_entry));
    map_entries[map_count].line = line;
    map_entries[map_count].offset = code_length;
    map_count++;
    map_last_line = line;
}

// the place (RVA) of .data; set in layout, read in map_globals
int data_rva = 0;

// the structs: "struct name bytes", then "field struct name offset type" for each field (its offset in bytes; the
// type as below); the variables of the top level: "global name address type" (i32, u32, pchar, s:name*, i32[n],
// u32[n], char[n], s:name a struct, s:name[n] an array of structs, i32[3][4] one of more dimensions); the constants:
// "const name value i32"
void map_globals() {
    for (int n = 0; n < struct_total; n++) {
        map_str("struct ");
        map_token(sdefs[n].name);
        map_str(" ");
        map_int(sdefs[n].size);
        map_newline();
        for (int f = sdefs[n].first; f < sdefs[n].first + sdefs[n].fields; f++) {
            map_str("field ");
            map_token(sdefs[n].name);
            map_str(" ");
            map_token(fdefs[f].name);
            map_str(" ");
            map_int(fdefs[f].bytes);
            map_str(" ");
            if (fdefs[f].access == 1) map_str("u8");
            else if (fdefs[f].access == 2) map_str("u16");
            else if (fdefs[f].access == 3) map_str("i16");
            else if (fdefs[f].count > 0) {
                map_array(fdefs[f].type);
                map_sizes(fdefs[f].count, 0, 0);
            } else map_type(fdefs[f].type);
            map_newline();
        }
    }
    for (int i = 0; i < sym_total; i++) {
        int k = syms[i].kind;
        if (k == SK_CONST) {
            map_str("const ");
            map_token(syms[i].name);
            map_str(" ");
            map_int(syms[i].value);
            map_str(" i32");
            map_newline();
        } else if (k == SK_GLOBAL || k == SK_ARRAY) {
            map_str("global ");
            map_token(syms[i].name);
            map_str(" ");
            map_address(data_rva + syms[i].offset);
            map_str(" ");
            int t = syms[i].type;
            if (k == SK_GLOBAL || is_struct_val(t)) map_type(t);
            else {
                // an array (also of structs): its element and its sizes
                map_array(t);
                map_sizes(syms[i].count, syms[i].dims, syms[i].ndims);
            }
            map_newline();
        }
    }
}

// ========== PARSER: the second pass, which calls the operations ==========

// ---------- expressions ----------
// Each function of an expression reads its part, leaves the value in eax (code) and returns its type: TY_NUMBER is
// a number of the source, which goes with int and unsigned.

// the strings of the program
struct str {
    int token;
    int offset;         // its place in the data
};
struct str *strs = 0;
int string_count = 0;

// the parameters and locals of the current function; a local lives to the end of its block
struct local {
    int name;           // its token
    int type;
    int offset;         // its place in the frame (an array, a struct: its slot with the highest number, as x86 has it)
    int live;
    int slots;          // an array, a struct: its slots of 4 bytes one behind the other (else 0)
    int count;          // an array: its elements (its type is that of a pointer to them: char buf[80] TY_PCHAR)
    int global;         // a static variable (offset 0): its symbol, a global with the name of a local; else -1
    int dims, ndims;    // an array of more dimensions, also a parameter int m[][4]: as in struct sym
};
struct local *locals = 0;
int local_count = 0, local_slots = 0;

int expr();
int comma_expr();
int place_end(int i);
int closing_end(int i);
int assign_op_at(int k);
int assignment(int as_value, int pre_op);
void struct_operand(int want, int k);

// x86 and x64: op with the variable in memory, reg in the ModRM byte (the register, or the /r of an operation): the
// local l (from 0), else the global s ([g], x64: [rip + g])
void emit_mem_var(const char *op, int reg, int l, int s) {
    if (l >= 0) emit_mem_ebp_reg(op, reg, locals[l].offset);
    else {
        emit_hex_bytes(op);
        emit_byte(0x05 + 8 * reg);
        emit_fixup(FX_SYM, s);
    }
}

// Thumb, RISC-V and Xtensa: the variable into the second register of an operation (r1, a1, a3) instead of the value
// register: the local l (from 0), else the global s
void emit_var_second(int l, int s) {
    if (l >= 0) {
        int o = thumb_place(locals[l].offset);
        if (riscv()) {
            int base = RV_S0;
            if (o > 2047) {
                rv_number_to(RV_T0, (unsigned)o);
                rv_op(0, 0, RV_T0, RV_T0, RV_S0);       // add t0, t0, s0
                base = RV_T0;
                o = 0;
            }
            rv_lw(RV_A1, base, o);                      // lw a1, o(s0)
        } else if (xtensa()) {
            if (o <= 60) {
                emit_byte(0x38);                        // l32i.n a3, a15, o
                emit_byte((o / 4) * 16 + 15);
            } else if (o <= 1020) {
                emit_hex_bytes("32 2F");                // l32i a3, a15, o
                emit_byte(o / 4);
            } else {
                xtensa_number_to(3, (unsigned)o);
                emit_hex_bytes("FA 33 38 03");          // add.n a3, a3, a15; l32i.n a3, a3, 0
            }
        } else if (o <= 124) thumb(0x6801 + (o / 4) * 64 + 7 * 8);    // ldr r1, [r7, #o]
        else {
            thumb_number_to(3, (unsigned)o);                            // r3 = o
            thumb(0x58F9);                                              // ldr r1, [r7, r3]
        }
        return;
    }
    if (riscv()) {
        rv_data(RV_A1, FX_SYM, s);
        rv_lw(RV_A1, RV_A1, 0);                         // lw a1, 0(a1)
    } else if (xtensa()) {
        xtensa_literal(3, FX_SYM, s, 0);
        emit_hex_bytes("38 03");                        // l32i.n a3, a3, 0
    } else {
        thumb_literal(1, FX_SYM, s, 0);
        thumb(0x6809);                                  // ldr r1, [r1]
    }
}

int find_local(int k) {
    for (int i = 0; i < local_count; i++) {
        if (locals[i].live && toks_same(locals[i].name, k)) return i;
    }
    return -1;
}

// the local or parameter named by token k for the code at k, or -1; a static variable of the function is none (-1):
// its symbol goes into named_static, which variable_sym gives
int named_static = -1;

int find_variable(int k) {
    named_static = -1;
    int l = find_local(k);
    if (l >= 0 && locals[l].global >= 0) {
        named_static = locals[l].global;
        return -1;
    }
    return l;
}

// the place of the first byte of local l from the frame register (as the map gives it): an array or a struct on
// Thumb, Xtensa, RISC-V, ARM64 and WebAssembly from its slot with the lowest number (their slots go up from the
// register), a long long on ARM64 4 below the place of its slot
int local_place(int l) {
    int off = locals[l].offset;
    if (locals[l].slots > 1 && !intel()) off += 4 * (locals[l].slots - 1);
    int p = frame_place(off);
    if (arm64() && wide_type(locals[l].type) && off < 0 && locals[l].slots == 0) p -= 4;
    return p;
}

// the address of local or parameter l into eax: the frame register + its place
void emit_frame_address(int l) {
    if (intel()) {
        emit_mem_ebp("8D", locals[l].offset);                       // lea eax, [ebp + off] (x64: rbp)
        return;
    }
    int p = local_place(l);
    if (wasm()) {
        emit_hex_bytes("20 04");                                    // local.get $fp
        wasm_const(p);
        emit_hex_bytes("6A 21 01");                                 // i32.add; local.set $a
    } else if (arm64()) {
        if (p <= 4095) a64(0x910003A0 | ((unsigned)p << 10));       // add x0, x29, #p
        else {
            a64_number_to(17, (unsigned)p);
            a64(0x8B1103A0);                                        // add x0, x29, x17
        }
        if (based()) a64(0x4B1C0000);                               // sub w0, w0, w28 (a pointer is the offset)
    } else if (riscv()) {
        if (p <= 2047) rv_addi(RV_A0, RV_S0, p);                    // addi a0, s0, p
        else {
            rv_number_to(RV_A0, (unsigned)p);
            rv_op(0, 0, RV_A0, RV_A0, RV_S0);                       // add a0, a0, s0
        }
    } else if (xtensa()) {
        if (p <= 127) {
            emit_hex_bytes("22 CF");                                // addi a2, a15, p
            emit_byte(p);
        } else {
            xtensa_number_to(2, (unsigned)p);
            emit_hex_bytes("FA 22");                                // add.n a2, a2, a15
        }
    } else {
        thumb_number_to(0, (unsigned)p);
        thumb(0x19C0);                                              // adds r0, r0, r7
    }
}

// the symbol named by token k for the code at k, or -1; it is declared above k (as C wants it)
int lookup_declared(int k) {
    int s = find_sym(k);
    if (s >= 0 && syms[s].name > k) fail_name(toks[k].line, k, " is declared below: its declaration comes first");
    return s;
}

// the symbol of the name k that find_variable did not find as a local: a static variable of the function, else the
// symbol of the top level (lookup_declared)
int variable_sym(int k) {
    if (named_static >= 0) return named_static;
    return lookup_declared(k);
}

// TY_NUMBER is a literal: it goes with the signed int
int is_signed(int t) {
    return t == TY_I32 || t == TY_NUMBER;
}

// the error "<operator op>: <type a> with <type b>"
void err_types(int op, int a, int b) {
    msg_start();
    msg_operator(op);
    msg_str(": ");
    msg_type(a);
    msg_str(" with ");
    msg_type(b);
    if (wide_type(a) || wide_type(b)) msg_str(" (convert one side: (long long)x, (int)x)");
    err_msg();
}

// int, unsigned or a number: a value of 32 bits that may go with a pointer (p + n, p - n)
int int_type(int t) {
    return is_signed(t) || t == TY_U32;
}

// an int and an unsigned, in either order: C makes the int an unsigned (the same 32 bits)
int mixed_sign(int a, int b) {
    return (a == TY_I32 && b == TY_U32) || (a == TY_U32 && b == TY_I32);
}

// the warning "<operator op>: <type a> with <type b><what>", where the int becoming an unsigned changes the result
void warn_mixed(int op, int a, int b, const char *what) {
    msg_start();
    msg_operator(op);
    msg_str(": ");
    msg_type(a);
    msg_str(" with ");
    msg_type(b);
    msg_str(what);
    msg_str(" (an int below 0 becomes a large number; (int) on the unsigned side keeps the sign)");
    warn(toks[op].line, message);
}

// the types of the two sides of operator token op: the same, or a number of the source with anything (one of 64 bits
// with a long long, an unsigned long long and a number), or an int with an unsigned: an unsigned, as in C
int common_type(int a, int b, int op) {
    if (a == TY_NUMBER || (a == TY_N64 && wide_type(b))) return b;
    if (b == TY_NUMBER || (b == TY_N64 && wide_type(a))) return a;
    if (mixed_sign(a, b)) return TY_U32;
    if (a != b) err_types(op, a, b);
    return a;
}

// the operation on type t is one with a sign (int, long long, a number)
int signed_operation(int t) {
    return is_signed(t) || t == TY_I64 || t == TY_N64;
}

// the expression read last is the number 0 alone (C: the null pointer, the only number a pointer takes); set by expr
int expr_is_zero = 0;

// a value may go where a type is wanted; message (started by the caller) holds what it is. A number goes to an int or
// an unsigned; to a pointer only 0 (expr_is_zero: the expression read last), as in C.
void check_assign(int want, int got) {
    if (got == TY_NONE) {
        msg_str(": the function has no value");
        err_msg();
    }
    if (got == TY_NUMBER && is_pointer(want) && !expr_is_zero) {
        msg_str(": ");
        msg_type(want);
        msg_str(" wanted, a number given (a pointer takes 0 or a cast: (char *)n)");
        err_msg();
    }
    // (an int for an unsigned and back: the same 32 bits, as in C)
    if (got != TY_NUMBER && got != want && !(got == TY_N64 && wide_type(want)) && !mixed_sign(want, got)) {
        msg_str(": ");
        msg_type(want);
        msg_str(" wanted, ");
        msg_type(got);
        msg_str(" given");
        err_msg();
    }
    // a number (32 bits in eax) for a long long: widened with its sign
    if (got == TY_NUMBER && wide_type(want)) widen_value();
}

// a value of type t as a condition: a long long becomes 1 or 0 (an int; test rax, rax; setne; A64 cmp x0, #0; cset),
// so the code of a condition stays that of 32 bits; its type
int to_condition(int t) {
    if (!wide_type(t)) return t;
    if (arm64()) {
        a64(0xF100001F);                          // cmp x0, #0
        a64_cset(CC_NOT_EQUAL);
        return TY_I32;
    }
    emit_hex_bytes("48 85 C0");                   // test rax, rax
    emit_set_cc(CC_NOT_EQUAL);
    return TY_I32;
}

// the code of a cast from type from to type to: (long long) of an int widens with the sign (movsxd), of an unsigned
// or a pointer with zeros; a long long to a type of 32 bits keeps the low half and clears the high one (a value of 32
// bits has it 0 on x64: an address computed from it stays right). Any other cast is the same 32 bits, without code.
void emit_cast(int from, int to) {
    if (wide_type(to) && !wide_type(from)) {
        if (is_signed(from)) widen_value();
        else clear_high();
    } else if (wide_type(from) && !wide_type(to)) clear_high();
}

// the value in eax for a variable of 1 or 2 bytes (small its small_size): as a store keeps it (load 0: its low 8 or 16
// bits, of a short too), as a load gives it (load 1: a short with its sign)
void emit_narrow(int small, int load) {
    if (small == 1) emit_operator_number('&', 0, 255);
    else if (small == 3 && load) {
        emit_operator_number('<', 0, 16);
        emit_operator_number('>', 1, 16);
    } else if (small) emit_operator_number('&', 0, 0xFFFF);
}

// "f takes 2 argument(s)", with ... "f takes at least 1 argument(s)"
void err_args(int s) {
    msg_token_start(syms[s].name);
    msg_str(" takes ");
    if (syms[s].varargs) msg_str("at least ");
    msg_number(syms[s].param_count);
    msg_str(" argument(s)");
    err_msg();
}

// the token behind an argument of a call that starts at token k: its "," or the ")" of the call
int argument_end(int k) {
    while (!tok_is(k, ",") && !tok_is(k, ")")) {
        if (toks[k].kind == TK_EOF) err_here("\")\" expected");
        if (tok_is(k, "(") || tok_is(k, "[")) k = closing_end(k);
        else k++;
    }
    return k;
}

// the symbol of the function the second pass translates
int current_function = 0;

// the tokens where the arguments of a call of call_varargs start, from arg_token_top on (a call in an argument puts
// its own behind them)
int *arg_token = 0;
int arg_token_top = 0;

// argument i of a call (token at its start) onto the stack as call_func pushes it: its type checked against
// parameter i of function s (behind its ... any value), at arg_wide[at] whether it has 64 bits
void push_argument(int s, int i, int at) {
    int t = expr();
    if (i < syms[s].param_count) {
        msg_start();
        msg_str("argument ");
        msg_number(i + 1);
        msg_str(" of ");
        msg_token(syms[s].name);
        int want = value_type(param_types[syms[s].first_param + i]);
        check_assign(want, t);
        t = want;
    } else if (t == TY_NONE) err_here("a function without a value as an argument");
    wide = wide_type(t);
    emit_push();
    wide = 0;
    arg_wide = ensure_room_int(arg_wide, at);
    arg_wide[at] = wide_type(t);
    arg_pointer = ensure_room_int(arg_pointer, at);
    arg_pointer[at] = is_pointer(t);
}

// A call of function s of the program that has ... (token at the "("). The arguments behind the ... go onto the
// stack first, from the last one to the first, then the others as for any call: so its parameters lie where they lie
// without ... (the last one nearest), the first argument of ... right above them and each next one above that one,
// where va_arg finds them. (C leaves the order of the arguments open; here those of ... are computed first.)
int call_varargs(int s) {
    int base = arg_token_top, n = 0, k = token + 1, np = syms[s].param_count;
    if (!tok_is(k, ")")) {
        while (1) {
            arg_token = ensure_room_int(arg_token, base + n);
            arg_token[base + n] = k;
            n++;
            k = argument_end(k);
            if (!tok_is(k, ",")) break;
            k++;
        }
    }
    int paren = k, calls = call_base;
    if (n < np) {
        token = paren;
        err_args(s);
    }
    arg_token_top = base + n;
    for (int j = 0; j < n; j++) {
        int i = n - 1 - j;                  // first the last one of ..., then the parameters from the first one
        if (j >= n - np) i = j - (n - np);
        token = arg_token[base + i];
        push_argument(s, i, calls + j);
        if (token != argument_end(arg_token[base + i])) err_here("\",\" or \")\" expected");
        call_base = calls + j + 1;
    }
    token = paren + 1;
    arg_token_top = base;
    call_base = calls;
    emit_call(s, n);
    return syms[s].type;
}

// the bytes of an argument of a function of the program on the stack: 4, on x64 8, on ARM64 16
int arg_bytes() {
    if (arm64()) return 16;
    if (x64()) return 8;
    return 4;
}

// va_start, va_arg, va_end or va_copy at token k (after #include <stdarg.h>)
int va_word(int k) {
    return stdarg && toks[k].kind == TK_NAME && token_in(k, "va_start va_arg va_end va_copy ") && tok_is(k + 1, "(");
}

// the local va_list named at token: its number
int va_local() {
    int k = expect_name(), l = find_variable(k);
    if (l < 0 || locals[l].slots > 0 || locals[l].type != TY_PCHAR) err_name(k, " is no local va_list");
    return l;
}

// va_start(ap, last), va_arg(ap, type), va_end(ap), va_copy(to, from) (token at the name). The arguments of ... lie
// above the parameters (the first parameter is the deepest of them), the first argument of ... nearest
// (call_varargs), arg_bytes each; ap points at the next one: va_start puts it above the first parameter (C names the
// last one there), va_arg reads the value there and moves ap on. va_end has nothing to do. The type (of va_arg; the
// others have no value).
int va_builtin() {
    int k = token, t = TY_NONE;
    token += 2;
    int l = va_local();
    if (tok_is(k, "va_start")) {
        expect(",");
        int p = expect_name(), q = find_variable(p), s = current_function;
        if (!syms[s].varargs) err_name(k, ": va_start only in a function with ...");
        if (q != syms[s].param_count - 1) err_name(p, " is not the last parameter, the one in front of the ...");
        emit_frame_address(0);                          // the first parameter is local 0
        emit_operator_number('+', 0, (unsigned)arg_bytes());
        emit_store_local(locals[l].offset);
    } else if (tok_is(k, "va_arg")) {
        expect(",");
        int at = token;
        t = parse_type(0);
        if (t != TY_I32 && t != TY_U32 && !is_pointer(t) && !wide_type(t))
            err_name(at, ": va_arg takes int, unsigned, a pointer or long long (C passes the others so)");
        emit_load_local(locals[l].offset);
        emit_operator_number('+', 0, (unsigned)arg_bytes());
        emit_store_local(locals[l].offset);
        emit_operator_number('-', 0, (unsigned)arg_bytes());
        emit_push();
        emit_number(0);
        if (wide_type(t)) emit_element_load(8);
        else emit_element_load(4);
    } else if (tok_is(k, "va_copy")) {
        expect(",");
        emit_load_local(locals[va_local()].offset);
        emit_store_local(locals[l].offset);
    }
    expect(")");
    return t;
}

// a block of the frame for a struct of type t without a name (token k; it is not live: find_local does not find it,
// the map leaves it out); its number
int hidden_block(int k, int t) {
    int w = sdefs[struct_of(t)].words;
    if (eight_byte_base(t)) local_slots += local_slots % 2;
    local_slots += w;
    locals = (struct local *)ensure_room((char *)locals, local_count, sizeof(struct local));
    locals[local_count].name = k;
    locals[local_count].type = t;
    locals[local_count].offset = -4 * local_slots;
    locals[local_count].live = 0;
    locals[local_count].slots = w;
    locals[local_count].count = 0;
    locals[local_count].global = -1;
    locals[local_count].dims = 0;
    locals[local_count].ndims = 0;
    local_count++;
    return local_count - 1;
}

int call_func(int s) {
    if (syms[s].exported)
        err_name(syms[s].name, " is exported (__stdcall): other programs call it; the DLL calls a function of its own "
                               "without __stdcall (one that both call)");
    if (syms[s].callback)
        err_name(syms[s].name, " is __stdcall: Windows calls it (the program can with CallWindowProcA)");
    if (syms[s].varargs && syms[s].kind == SK_FUNC) return call_varargs(s);
    expect("(");
    int n = 0;
    // the arguments of this call in arg_wide from base on (a call in an argument puts its own behind them)
    int base = call_base;
    while (!is_op(")")) {
        if (n > 0) expect(",");
        if (n >= syms[s].param_count && !syms[s].varargs) err_args(s);
        int pt = TY_NONE;
        if (n < syms[s].param_count) pt = param_types[syms[s].first_param + n];
        if (is_struct_val(pt)) {
            // a struct: its address (the function copies it)
            struct_operand(pt, syms[s].name);
            emit_push();
            arg_wide = ensure_room_int(arg_wide, base + n);
            arg_wide[base + n] = 0;
            arg_pointer = ensure_room_int(arg_pointer, base + n);
            arg_pointer[base + n] = 0;
            n++;
            call_base = base + n;
            continue;
        }
        int t = expr();
        if (n < syms[s].param_count) {
            msg_start();
            msg_str("argument ");
            msg_number(n + 1);
            msg_str(" of ");
            msg_token(syms[s].name);
            int want = value_type(param_types[syms[s].first_param + n]);
            check_assign(want, t);
            t = want;
        } else if (t == TY_NONE) err_here("a function without a value as an argument");
        // (an argument for ... is 4 bytes of any type, as C passes an int, an unsigned or a pointer; a long long 8)
        wide = wide_type(t);
        emit_push();
        wide = 0;
        arg_wide = ensure_room_int(arg_wide, base + n);
        arg_wide[base + n] = wide_type(t);
        arg_pointer = ensure_room_int(arg_pointer, base + n);
        arg_pointer[base + n] = is_pointer(t);
        n++;
        call_base = base + n;
    }
    token++;
    if (n < syms[s].param_count) err_args(s);
    call_base = base;
    if (is_struct_val(syms[s].type)) {
        // a struct as the value: a block of the caller for it (counted by type_words_in_body), its address the last
        // argument
        int l = hidden_block(token - 1, syms[s].type);
        emit_frame_address(l);
        emit_push();
        n++;
    }
    emit_call(s, n);
    return value_type(syms[s].type);
}

// "(a, b)" behind a pointer to a function of type t (in eax): the call through it; the type of its value
int call_pointer(int t) {
    int n = t - TY_FUNC, got = 0;
    emit_push();
    expect("(");
    while (!is_op(")")) {
        if (got > 0) expect(",");
        if (got >= sig_count[n]) err_here("too many arguments for the pointer to a function");
        int a = expr();
        msg_start();
        msg_str("argument ");
        msg_number(got + 1);
        msg_str(" of the call through a pointer");
        int want = value_type(sig_params[sig_first[n] + got]);
        check_assign(want, a);
        wide = wide_type(want);
        emit_push();
        wide = 0;
        got++;
    }
    token++;
    if (got < sig_count[n]) err_here("too few arguments for the pointer to a function");
    emit_call_pointer(got);
    return sig_ret[n];
}

// the name emit_name loaded last (its token) when it is an array of more dimensions, its sizes (dims, ndims); postfix
// takes them for the chain behind that name
int dims_token = -1, dims_at = 0, dims_count = 0;

// a short variable of type t just loaded: its sign (its word holds it with zeros above); not a variable alone for an
// operation with it in memory then (right_operand_alone)
void small_load(int t) {
    if (t != TY_I16) return;
    emit_narrow(3, 1);
    var_end = -1;
}

// the type of a pointer to function s of the program
int func_type_of(int s) {
    return func_type(value_type(syms[s].type), syms[s].param_count, param_types + syms[s].first_param);
}

// the name of function s (token k) as a value: its address, a pointer to it (not one of a DLL, of the libc, of the
// board or with ...)
int function_value(int k, int s) {
    if (syms[s].kind != SK_FUNC)
        err_twice(k, " has no body here: ", "(...) calls it (a pointer takes a function of the program)");
    if (syms[s].varargs) err_name(k, ": a pointer to a function with ... is not there");
    emit_func_address(s);
    return func_type_of(s);
}

// the value of the name of token k (local l, else symbol s) into eax; its type. An array is the address of its first
// element.
int emit_name(int k, int l, int s) {
    dims_token = -1;
    if (l >= 0 && locals[l].ndims > 1) {
        dims_token = k;
        dims_at = locals[l].dims;
        dims_count = locals[l].ndims;
    } else if (l < 0 && syms[s].ndims > 1) {
        dims_token = k;
        dims_at = syms[s].dims;
        dims_count = syms[s].ndims;
    }
    var_start = code_length;
    var_fixups = fixup_count;
    var_local = l;
    var_sym = s;
    if (l >= 0 && locals[l].slots > 0) {
        // a local array: its address, a pointer to its first element; a local struct: its address (as a global one)
        var_end = -1;
        emit_frame_address(l);
        return locals[l].type;
    }
    if (l >= 0) {
        wide = wide_type(locals[l].type);
        emit_load_local(locals[l].offset);
        wide = 0;
        var_end = code_length;
        small_load(locals[l].type);
        return value_type(locals[l].type);
    }
    var_end = -1;
    if (syms[s].kind == SK_CONST) {
        emit_number((unsigned)syms[s].value);
        return TY_NUMBER;
    }
    if (syms[s].kind == SK_GLOBAL) {
        wide = wide_type(syms[s].type);
        emit_global(s, 0);
        wide = 0;
        var_end = code_length;
        small_load(syms[s].type);
        return value_type(syms[s].type);
    } else if (syms[s].kind == SK_ARRAY) emit_address(s);
    else if (syms[s].callback) {
        if (x64()) {
            emit_hex_bytes("8D 05");        // lea eax, [rip + the function] (the program lies below 2 GB)
            emit_fixup(FX_FUNC, s);
        } else if (arm64()) a64_data(0, FX_FADDR, s);     // adrp x0, the function; add x0, x0, :lo12:
        else if (windows_arm()) thumb_literal(0, FX_FADDR, s, 0);   // ldr r0, its address + 1 (Thumb)
        else {
            emit_byte(0xB8);                // mov eax, the address of the function
            emit_fixup(FX_FADDR, s);
        }
        return TY_U32;
    } else return function_value(k, s);
    return syms[s].type;
}

// how an element behind pointer t is read and written (element_load, _peek, _store): 1 a char, 2 an unsigned short,
// 3 a short (2 bytes, read with its sign), 4 an int, an unsigned, a pointer, 8 a long long
int access_size(int t) {
    if (t == TY_PCHAR) return 1;
    if (t == TY_PU16) return 2;
    if (t == TY_PI16) return 3;
    if (t == TY_PI64 || t == TY_PU64) return 8;
    return 4;
}

// "[i]" behind a pointer of type t (in eax): the pointer and the index onto the stack; its access_size
int index_of(int k, int t) {
    if (!is_pointer(t) && tok_is(k, "(")) err_here("only a pointer or an array takes an index");
    if (!is_pointer(t)) err_name(k, " is no pointer: only a pointer or an array takes an index");
    token++;
    emit_push();
    int i = expr();
    if (i == TY_NONE || is_pointer(i)) err_here("the index is a number");
    if (wide_type(i)) err_here("the index is an int: a long long takes a cast, p[(int)i]");
    expect("]");
    return access_size(t);
}

// The chain behind a name: [i], .f and ->f, as in p[i], g.f, a[i].f, p->next->n, p->name[j]. The place reached last
// waits (chain_size, an access_size): its pointer on the stack, its index in eax (an element p[i], a field: its place
// in words);
// so p[i] = e and p->f = e store there, and & takes its address. A struct reached by a[i], and a global struct, waits
// the same way (TY_SVAL): only a field behind it, or &, make a value of it.
int chain_size = 0;
int chain_fields = 0;       // the chain has a field (a message names the place by its tokens)
int chain_end = 0;          // the token behind the chain
int chain_call = 0;         // the chain ends with a call through a pointer to a function (ops[i](a, b))
int struct_place_ok = 0;    // *p of a pointer to a struct may wait as a place (struct_operand, an assignment)

// the waiting place as an address in eax: the pointer + the index * its size
void chain_address() {
    if (chain_size == 4) emit_operator_number('<', 0, 2);
    if (chain_size == 8) emit_operator_number('<', 0, 3);
    if (chain_size == 2 || chain_size == 3) emit_operator_number('<', 0, 1);
    emit_right_operand();
    emit_operator('+', 0);
    chain_size = 0;
}

// field name (token at token) of struct n: its number
int field_of(int n) {
    int k = expect_name();
    for (int i = sdefs[n].first; i < sdefs[n].first + sdefs[n].fields; i++) {
        if (toks_same(fdefs[i].name, k)) return i;
    }
    msg_start();
    msg_token(k);
    msg_str(" is no field of struct ");
    msg_token(sdefs[n].name);
    err_msg();
    return 0;
}

// the chain behind name k, whose value (of type t) is in eax (a global struct: its address); keep: the place reached
// last waits (chain_size; 0: the value is in eax), else its value is in eax. The type of the place or value.
int postfix(int k, int t, int keep) {
    chain_size = 0;
    chain_fields = 0;
    chain_call = 0;
    int first = token, md = 0, nd = 0;
    if (dims_token == k) {
        md = dims_at;
        nd = dims_count;
    }
    dims_token = -1;
    if (is_struct_val(t)) {
        // a global struct: its address, the index 0
        emit_push();
        emit_number(0);
        chain_size = 4;
    }
    while (is_op("[") || is_op(".") || is_op("->") || (is_op("(") && is_func_ptr(t))) {
        if (is_op(".")) {
            if (!is_struct_val(t)) {
                if (has_struct(t)) err_here("a pointer to a struct takes ->: p->field");
                err_here(". stands behind a struct: g.field, a[i].field");
            }
        } else {
            if (is_struct_val(t)) err_here("a struct takes . and a field: g.field, a[i].field");
            if (chain_size > 0) {
                emit_element_load(chain_size);
                chain_size = 0;
            }
        }
        chain_call = 0;
        if (is_op("(")) {
            t = call_pointer(t);
            chain_call = 1;
        } else if (is_op("[")) {
            if (token > first && !is_pointer(t)) err_here("only a pointer or an array takes an index");
            int size = index_of(k, t), row = 0, array = t;
            if (nd > 1) {
                // an array of more dimensions: the index of the element (m[i][j]: i * 4 + j); fewer indices give
                // the address of the first element of their row
                int used = 1;
                while (used < nd && is_op("[")) {
                    emit_operator_number('*', 1, (unsigned)dim_list[md + used]);
                    emit_push();
                    token++;
                    int i = expr();
                    if (i == TY_NONE || is_pointer(i)) err_here("the index is a number");
                    if (wide_type(i)) err_here("the index is an int: a long long takes a cast, p[(int)i]");
                    expect("]");
                    emit_right_operand();
                    emit_operator('+', 0);
                    used++;
                }
                if (used < nd) {
                    row = dims_below(md, nd, used - 1);
                    emit_operator_number('*', 1, (unsigned)row);
                }
                nd = 0;
            }
            if (has_struct(t)) {
                // a struct of an array: the index in words; in bytes when its size is no multiple of 4 (only chars
                // and shorts in it)
                int n = struct_of(t);
                if (sdefs[n].size % 4 != 0) {
                    if (sdefs[n].size > 1) emit_operator_number('*', 1, (unsigned)sdefs[n].size);
                    chain_size = 1;
                } else {
                    if (sdefs[n].words > 1) emit_operator_number('*', 1, (unsigned)sdefs[n].words);
                    chain_size = 4;
                }
                t = struct_val(n);
            } else {
                // an element: a char or an int (both int), an unsigned, a long long (8 bytes)
                chain_size = size;
                t = pointed_to(t);
            }
            if (row > 0) {
                // a row: the address of its first element, a pointer as the array is
                chain_address();
                t = array;
            }
        } else {
            int arrow = is_op("->");
            if (arrow && !is_struct_ptr(t)) err_here("-> stands behind a pointer to a struct: p->field");
            token++;
            int f = field_of(struct_of(t)), off = fdefs[f].offset, at = fdefs[f].bytes, small = fdefs[f].access;
            chain_fields = 1;
            t = fdefs[f].type;
            if (fdefs[f].count > 0) {
                // an array in the struct: its address (behind . with an index in words: the field in words, when it
                // lies on a multiple of 4)
                if (arrow) {
                    if (at > 0) emit_operator_number('+', 1, (unsigned)at);
                } else if (chain_size == 4 && at % 4 == 0) {
                    if (off > 0) emit_operator_number('+', 1, (unsigned)off);
                    chain_address();
                } else {
                    chain_address();
                    if (at > 0) emit_operator_number('+', 1, (unsigned)at);
                }
                chain_size = 0;
            } else if (small > 0) {
                // a char or a short alone: an element behind the address of the struct, its index the place in
                // bytes (a short: in units of 2)
                if (!arrow) chain_address();
                emit_push();
                if (small == 1) emit_number((unsigned)at);
                else emit_number((unsigned)(at / 2));
                chain_size = small;
            } else if (wide_type(t)) {
                // a long long (on a multiple of 8): the index in units of 8 bytes; behind . the address first
                if (!arrow) {
                    if (off > 0) emit_operator_number('+', 1, (unsigned)off);
                    chain_address();
                }
                emit_push();
                if (arrow) emit_number((unsigned)(off / 2));
                else emit_number(0);
                chain_size = 8;
            } else {
                if (arrow) {
                    emit_push();
                    emit_number((unsigned)off);
                } else if (off > 0) emit_operator_number('+', 1, (unsigned)off);
                chain_size = 4;
            }
        }
    }
    chain_end = token;
    if (!keep && chain_size > 0) {
        if (is_struct_val(t)) err_here("a struct gives a value by a field (g.field) or by & (&g)");
        emit_element_load(chain_size);
        chain_size = 0;
    }
    return t;
}

// "(e)" (the token at the "(") and the chain behind it: (p + 1)->field, (p + 1)[i], (q)->next; e is a value in eax,
// the chain goes on from it as from the value of a call (keep as in postfix). The type.
int paren_postfix(int keep) {
    int k = token;
    token++;
    int t = comma_expr();
    expect(")");
    return postfix(k, t, keep);
}

int primary() {
    if (is_word("sizeof")) {
        emit_number((unsigned)parse_sizeof());
        return TY_NUMBER;
    }
    if (toks[token].kind == TK_NUMBER && toks[token].wide) {
        emit_wide_number((unsigned)toks[token].value, (unsigned)toks[token].high);
        token++;
        if (toks[token - 1].wide == 2) return TY_U64;
        return TY_N64;
    }
    if (toks[token].kind == TK_NUMBER) {
        emit_number((unsigned)toks[token].value);
        token++;
        // as in C: a hex number from 0x80000000 on is unsigned, and one with U behind it (start 1)
        if (toks[token - 1].value < 0 || toks[token - 1].start) return TY_U32;
        return TY_NUMBER;
    }
    if (toks[token].kind == TK_STRING) {
        strs = (struct str *)ensure_room((char *)strs, string_count, sizeof(struct str));
        strs[string_count].token = token;
        string_count++;
        emit_string_address(string_count - 1);
        token++;
        return TY_PCHAR;
    }
    if (va_word(token)) {
        int k = token;
        return postfix(k, va_builtin(), 0);
    }
    int end = place_end(token);
    if (end >= 0 && (tok_is(end, "++") || tok_is(end, "--"))) return assignment(1, -1);    // x++, p[i]--, (*p)++
    if (is_op("(")) return paren_postfix(0);
    if (toks[token].kind != TK_NAME) err_here("a value expected");
    int k = expect_name(), l = find_variable(k), s = -1;
    if (l < 0) {
        s = variable_sym(k);
        if (s < 0) fail_name(toks[k].line, k, " is not known");
        if (is_function(s) && is_op("(")) return postfix(k, call_func(s), 0);
    }
    return postfix(k, emit_name(k, l, s), 0);
}

int dereference();

// a struct as a value where C copies it (the right side of =, B6): of type want (place k names the left side, for a
// message), its address into eax: a variable, an element, *p, a value in parentheses
void struct_operand(int want, int k) {
    int t = 0;
    struct_place_ok = 1;
    if (is_op("*")) t = dereference();
    else if (is_op("(")) t = paren_postfix(1);
    else if (toks[token].kind == TK_NAME) {
        int n = expect_name(), l = find_variable(n), s = -1;
        if (l < 0) {
            s = variable_sym(n);
            if (s < 0) fail_name(toks[n].line, n, " is not known");
        }
        if (l < 0 && is_function(s) && is_op("(")) {
            // f() of a struct: the address of its block
            t = call_func(s);
            chain_size = 0;
        } else t = postfix(n, emit_name(n, l, s), 1);
    } else err_here("a struct expected: a variable, a[i], *p, p->s or f()");
    struct_place_ok = 0;
    if (chain_size > 0 && is_struct_val(t)) chain_address();
    else if (chain_size > 0) {
        emit_element_load(chain_size);
        chain_size = 0;
    }
    if (t != want) {
        msg_token_start(k);
        msg_str(": ");
        msg_type(want);
        msg_str(" wanted, ");
        msg_type(t);
        msg_str(" given");
        err_msg();
    }
}

// &place: the address of a local or parameter, an element, a field or a struct (&x, &buf[i], &p->n, &g, &a[i],
// &(p + 1)->n); its pointer type
int address_of() {
    int op = token;
    token++;
    int t = TY_NONE;
    if (is_op("(")) t = paren_postfix(1);
    else {
        int k = expect_name(), l = find_variable(k), s = -1;
        if (l < 0) {
            s = variable_sym(k);
            if (s < 0) fail_name(toks[k].line, k, " is not known");
            // &f of a function: its address, as f alone
            if (syms[s].kind == SK_FUNC || syms[s].kind == SK_EXTERN || syms[s].kind == SK_AT) {
                if (syms[s].callback) return emit_name(k, l, s);
                return function_value(k, s);
            }
        }
        int alone = !is_op("[") && !is_op(".") && !is_op("->");
        int array = l >= 0 && locals[l].count > 0;
        if (l < 0) array = syms[s].kind == SK_ARRAY && !is_struct_val(syms[s].type);
        if (alone && array)
            err_name(k, " is an array: its name is the address already (a, &a[i])");
        if ((l >= 0 && locals[l].slots == 0 && alone) || (l < 0 && syms[s].kind == SK_GLOBAL && alone)) {
            // &x of a local or parameter (its place in the frame), of a global variable (its address)
            if (l >= 0) t = locals[l].type;
            else t = syms[s].type;
            int p = TY_PINT;
            if (t == TY_U8) p = TY_PCHAR;           // char c: a char * to its byte (the lowest of its word)
            else if (t == TY_I16) p = TY_PI16;
            else if (t == TY_U16) p = TY_PU16;
            else if (is_pointer(t)) p = t + TY_DEEP;
            else if (t == TY_U32) p = TY_PU32;
            else if (t == TY_I64) p = TY_PI64;
            else if (t == TY_U64) p = TY_PU64;
            else if (t != TY_I32) err_optype(op, ": not for ", t, "");
            if (l >= 0) emit_frame_address(l);
            else emit_address(s);
            return p;
        }
        t = postfix(k, emit_name(k, l, s), 1);
    }
    if (chain_size == 0) err_here("& takes a variable, an element, a field or a struct: &x, &p[i], &p->field, &g");
    int p = TY_PINT;
    if (is_struct_val(t)) p = struct_ptr(struct_of(t));
    else if (is_pointer(t)) p = t + TY_DEEP;
    else if (chain_size == 1) p = TY_PCHAR;
    else if (chain_size == 2) p = TY_PU16;
    else if (chain_size == 3) p = TY_PI16;
    else if (t == TY_U32) p = TY_PU32;
    else if (t == TY_I64) p = TY_PI64;
    else if (t == TY_U64) p = TY_PU64;
    else if (t != TY_I32) err_optype(op, ": not for ", t, "");
    chain_address();
    return p;
}

int unary();

// *p (the token at the *): the same as p[0], with its code: the pointer onto the stack, the index 0 in eax; the
// place waits (chain_size 1 or 4). The type of the place.
int dereference() {
    int op = token;
    token++;
    int t = unary();
    if (is_struct_ptr(t) && !struct_place_ok)
        err_optype(op, ": not for ", t, " (a struct is no value: p->field)");
    if (!is_pointer(t)) err_optype(op, ": not for ", t, " (* takes a pointer)");
    if (is_struct_ptr(t)) {
        // *p of a struct as a place or a value to copy (*p = *q): it waits, as a[i] of a struct
        emit_push();
        emit_number(0);
        chain_size = 4;
        return struct_val(struct_of(t));
    }
    if (is_func_ptr(t)) {
        // *f of a pointer to a function: f itself, as in C ((*f)(x) calls it)
        chain_size = 0;
        return t;
    }
    emit_push();
    emit_number(0);
    chain_size = access_size(t);
    return pointed_to(t);
}

int unary() {
    if (is_op("*")) {
        int op = token;
        int t = dereference();
        if (is_struct_val(t)) err_optype(op, ": not for ", struct_ptr(struct_of(t)), " (a struct is no value: p->field)");
        if (chain_size > 0) emit_element_load(chain_size);
        chain_size = 0;
        return t;
    }
    if (is_op("-") || is_op("~")) {
        int op = token;
        token++;
        int r = unary();
        if (r == TY_NONE || is_pointer(r)) err_optype(op, ": not for ", r, "");
        wide = wide_type(r);
        if (tok_is(op, "-")) emit_negate();
        else emit_invert();
        wide = 0;
        return r;
    }
    if (is_op("!")) {
        token++;
        int r = unary();
        if (r == TY_NONE) err_here("! of a function without a value");
        to_condition(r);
        emit_logical_not();
        return TY_I32;
    }
    if (is_op("&")) return address_of();
    if (is_op("++") || is_op("--")) {
        token++;
        return assignment(1, token - 1);                    // ++x, --p[i]: the new value
    }
    if (is_op("(") && type_start(token + 1)) {
        // a cast: (int)x, (unsigned)x, (char *)x, (int *)x, (unsigned *)x, (struct name *)x, (DWORD)x with a typedef;
        // the same 32 bits; to and from long long (emit_cast)
        token++;
        int t = parse_type(0);
        expect(")");
        int from = unary();
        if (from == TY_NONE) err_here("a function without a value cannot be converted");
        emit_cast(from, value_type(t));
        // (char)x, (short)x, (unsigned short)x: its 8 or 16 bits as an int
        emit_narrow(small_size(t), 1);
        return value_type(t);
    }
    return primary();
}

// the place of the push eax in front of a right operand that is a number alone (parse_binary_level), else -1
int right_number_at = -1;

// the same for a right operand that is a variable alone on x86 and x64 (its local or global from emit_name): an
// operation of binary takes it from memory, cmp eax, [x] or add eax, [x]; on Thumb, RISC-V and Xtensa it goes straight
// into the second register of the operation instead of the push, the load and the pop
int right_var_at = -1, right_var_fixups = 0, right_var_local = -1, right_var_sym = -1;

// the right operand from push_at on (its push ends at push_end) a number alone or a variable alone, with no label
// between: right_number_at or right_var_at for binary
void right_operand_alone(int push_at, int push_end) {
    if (label_last > push_at) return;
    if (number_start == push_end && number_end == code_length) right_number_at = push_at;
    else if ((intel() || thumb_code() || riscv() || xtensa()) && var_start == push_end && var_end == code_length) {
        right_var_at = push_at;
        right_var_fixups = var_fixups;
        right_var_local = var_local;
        right_var_sym = var_sym;
    }
}

// op eax, [x] instead of the push, the load of the variable x and the pop (mov ecx, eax; pop eax) of the right
// operand; op is that of op eax, ecx with r/m the other way round (03 add, 2B sub, 23 and, 0B or, 33 xor, 3B cmp,
// 0F AF imul)
void operate_with_var(int var_at, const char *op) {
    take_back(var_at);
    fixup_count = right_var_fixups;
    rex_w();
    emit_mem_var(op, 0, right_var_local, right_var_sym);
}

// an operation of long long (wide) with a number on one side: the number has 32 bits in eax / w0 (left) or ecx / w1
// (right), widened here with its sign
void widen_numbers(int l, int r) {
    if (!wide) return;
    if (l == TY_NUMBER) widen_value();
    if (r == TY_NUMBER) widen_second();
}

// Thumb, RISC-V, Xtensa: the push, the load of the variable x and the pop taken back, x into the second register; the
// operation behind it as with any right operand
void var_to_second(int var_at) {
    take_back(var_at);
    fixup_count = right_var_fixups;
    emit_var_second(right_var_local, right_var_sym);
}

// the bytes of what pointer type t points to (int *, unsigned *: 4; struct name *: the struct; char *: 1)
int element_size(int t) {
    if (is_struct_ptr(t)) return sdefs[struct_of(t)].size;
    if (t == TY_PCHAR) return 1;
    if (short_pointer(t)) return 2;
    if (t == TY_PI64 || t == TY_PU64) return 8;
    return 4;
}

// sizeof of an expression: the type of the place sizeof_operand reached (as postfix gives it), its size in bytes
int sizeof_type = 0;

// the size of what a place of type t holds: a struct its bytes, anything else 4 (an int, an unsigned, a pointer)
int value_size(int t) {
    if (is_struct_val(t)) return sdefs[struct_of(t)].size;
    if (t == TY_U8) return 1;
    if (short_base(t)) return 2;
    if (wide_type(t)) return 8;
    return 4;
}

// The operand of sizeof (sizeof x, sizeof(x), sizeof p[0], sizeof *p, sizeof p->field), read without code (C does
// not compute it either): a name and its chain of [i], .f and ->f, *x, (x). Its size: an array all its elements
// (char text[80]: 80; a field that is an array too), an element of a char * 1, a struct its bytes. The index is
// skipped (its tokens to the "]").
int sizeof_operand() {
    if (is_op("(")) {
        token++;
        int n = sizeof_operand();
        if (!is_op(")")) err_here("sizeof takes a variable and its chain, no computation: sizeof(x), sizeof(p[0])");
        token++;
        return n;
    }
    if (is_op("*")) {
        token++;
        sizeof_operand();
        int t = sizeof_type;
        if (!is_pointer(t)) err_type(token - 1, ": * takes a pointer, not ", t, "");
        sizeof_type = pointed_to(t);
        if (t == TY_PCHAR || short_pointer(t)) return element_size(t);
        return value_size(sizeof_type);
    }
    if (toks[token].kind != TK_NAME || is_keyword(token))
        err_here("sizeof takes a type or a variable: sizeof(int), sizeof x, sizeof p[0], sizeof *p, sizeof p->field");
    int k = token;
    token++;
    int t = TY_NONE, n = 4, l = find_variable(k), md = 0, nd = 0, used = 0;
    if (l >= 0) {
        md = locals[l].dims;
        nd = locals[l].ndims;
        t = locals[l].type;
        n = value_size(t);
        if (locals[l].count > 0) n = locals[l].count * element_size(t);      // an array: all its elements
    } else {
        int s = variable_sym(k);
        if (s < 0) fail_name(toks[k].line, k, " is not known");
        t = syms[s].type;
        md = syms[s].dims;
        nd = syms[s].ndims;
        if (syms[s].kind == SK_CONST) t = TY_NUMBER;
        else if (syms[s].kind == SK_ARRAY && has_struct(t)) n = syms[s].count * sdefs[struct_of(t)].size;
        else if (syms[s].kind == SK_ARRAY) n = syms[s].count * element_size(t);
        else if (syms[s].kind == SK_GLOBAL) n = value_size(t);
        else err_name(k, " is a function: sizeof takes a variable");
    }
    while (is_op("[") || is_op(".") || is_op("->")) {
        if (is_op("[")) {
            if (!is_pointer(t)) err_name(k, " is no pointer: only a pointer or an array takes an index");
            int depth = 0;
            while (1) {
                if (toks[token].kind == TK_EOF) err_here("\"]\" expected");
                if (is_op("[")) depth++;
                else if (is_op("]")) depth--;
                token++;
                if (depth == 0) break;
            }
            used++;
            if (used < nd) n = dims_below(md, nd, used - 1) * element_size(t);     // a row: its elements
            else {
                n = element_size(t);
                t = pointed_to(t);
            }
        } else {
            int arrow = is_op("->");
            if (arrow && !is_struct_ptr(t)) err_here("-> stands behind a pointer to a struct: p->field");
            if (!arrow && !is_struct_val(t)) err_here(". stands behind a struct: g.field, a[i].field");
            token++;
            int f = field_of(struct_of(t));
            t = fdefs[f].type;
            n = value_size(t);
            if (fdefs[f].count > 0) n = fdefs[f].count * element_size(t);
            if (fdefs[f].access == 1) n = 1;
            if (fdefs[f].access > 1) n = 2;
        }
    }
    sizeof_type = t;
    return n;
}

// eax times n (the size of an element): a shift for a power of 2
void scale_eax(int n) {
    int k = 0;
    while (k < 31 && (1 << k) < n) k++;
    if ((1 << k) != n) emit_operator_number('*', 1, (unsigned)n);
    else if (k > 0) emit_operator_number('<', 1, (unsigned)k);
}

// operator token op between the left value (type l, on the stack) and the right one (type r, in eax): the types
// checked, the code with the result in eax; the type of the result. The same for x + y and x += y. A comparison with
// a number alone on the right (right_number_at) takes back the push and the mov and compares with the number.
int binary(int op, int l, int r) {
    int number_at = right_number_at, var_at = right_var_at;
    right_number_at = -1;
    right_var_at = -1;
    if (l == TY_NONE || r == TY_NONE) err_here("a function without a value in an expression");
    int c = pool[toks[op].start];
    int twin = toks[op].length >= 2 && pool[toks[op].start + 1] == c;     // << >> <<= >>= (and ==)
    if (c == '=' || c == '!' || ((c == '<' || c == '>') && !twin)) {
        // a comparison: its condition (CC_), signed or unsigned by the type of both sides
        int both = common_type(l, r, op), cc = CC_ABOVE_EQUAL;
        if (mixed_sign(l, r) && c != '=' && c != '!') warn_mixed(op, l, r, ": compared as unsigned");
        wide = wide_type(both);
        if (wide && l == TY_NUMBER) var_at = -1;
        if (tok_is(op, "==")) cc = CC_EQUAL;
        else if (tok_is(op, "!=")) cc = CC_NOT_EQUAL;
        else if (signed_operation(both)) {
            if (tok_is(op, "<")) cc = CC_LESS;
            else if (tok_is(op, "<=")) cc = CC_LESS_EQUAL;
            else if (tok_is(op, ">")) cc = CC_GREATER;
            else cc = CC_GREATER_EQUAL;
        } else {
            if (tok_is(op, "<")) cc = CC_BELOW;
            else if (tok_is(op, "<=")) cc = CC_BELOW_EQUAL;
            else if (tok_is(op, ">")) cc = CC_ABOVE;
        }
        if (number_at >= 0) {
            take_back(number_at);               // the push and the number
            emit_compare_number(cc, number_value);
        } else if (var_at >= 0 && intel()) {
            operate_with_var(var_at, "3B");    // cmp eax, [x]
            emit_set_cc(cc);
        } else if (var_at >= 0) {
            var_to_second(var_at);
            emit_compare(cc);
        } else {
            emit_right_operand();
            widen_numbers(l, r);
            emit_compare(cc);
        }
        wide = 0;
        return TY_I32;
    }
    int t = l;
    if (c == '<' || c == '>') {
        // << and >>: the type of the left side
        if (is_pointer(l) || is_pointer(r)) err_types(op, l, r);
    } else if ((c == '+' || c == '-') && (l == TY_PCHAR || r == TY_PCHAR)) {
        // char * + n, n + char *, char * - n, char * - char * (an int)
        if (l == TY_PCHAR && r == TY_PCHAR && c == '-') t = TY_I32;
        else if (l == TY_PCHAR && int_type(r)) t = TY_PCHAR;
        else if (r == TY_PCHAR && int_type(l) && c == '+') t = TY_PCHAR;
        else err_types(op, l, r);
    } else if ((c == '+' || c == '-') && (is_pointer(l) || is_pointer(r))) {
        // int *, unsigned *, struct name *: p + n, p - n step by elements (n times their size); p - q of one type is
        // the number of elements between them. n + p would need the left value times the size while the right one
        // waits in the second register: not there (write p + n).
        if (is_pointer(l) && int_type(r)) {
            if (number_at >= 0) {
                take_back(number_at);           // the push and the number
                emit_operator_number(c, 1, number_value * (unsigned)element_size(l));
            } else {
                scale_eax(element_size(l));
                emit_right_operand();
                emit_operator(c, 1);
            }
            return l;
        }
        if (c == '-' && l == r) {
            emit_right_operand();
            emit_operator('-', 1);
            emit_divide_number('/', 1, (unsigned)element_size(l));
            return TY_I32;
        }
        if (c == '+' && is_pointer(r) && int_type(l)) err_optype(op, ": the pointer first: p + n (", r, ")");
        err_types(op, l, r);
    } else {
        t = common_type(l, r, op);
        if (mixed_sign(l, r) && (c == '/' || c == '%')) warn_mixed(op, l, r, ": divided as unsigned");
        if (is_pointer(t)) err_optype(op, ": not for ", t, " (a pointer takes p[i], p + n, p - n)");
    }
    // a long long: the operations with 64 bits; a number on the left is in eax with 32 (widened behind the pop)
    wide = wide_type(t);
    if (wide && l == TY_NUMBER) var_at = -1;
    int sign = signed_operation(t);
    if (number_at >= 0) {
        take_back(number_at);                   // the push and the number
        if (c == '/' || c == '%') emit_divide_number(c, sign, number_value);
        else emit_operator_number(c, sign, number_value);
    } else if (var_at >= 0 && !intel()) {
        var_to_second(var_at);
        emit_operator(c, sign);
    } else if (var_at >= 0 && char_in(c, "+-&|^*")) {
        const char *ops = "03";                       // add eax, [x]
        if (c == '-') ops = "2B";
        else if (c == '&') ops = "23";
        else if (c == '|') ops = "0B";
        else if (c == '^') ops = "33";
        else if (c == '*') ops = "0F AF";       // imul eax, [x]
        operate_with_var(var_at, ops);
    } else {
        emit_right_operand();
        if (c != '<' && c != '>') widen_numbers(l, r);      // (a shift count is an int in cl)
        emit_operator(c, sign);
    }
    wide = 0;
    return t;
}

// the operands of level (and the stronger ones behind it, unary at the end) with its operators between them; the
// type. parse_binary_level(0) is the entry point of the operators without && and ||.
int parse_binary_level(int level) {
    if (level == UNARY_LEVEL) return unary();
    int r = parse_binary_level(level + 1);
    while (toks[token].kind == TK_OP && token_in(token, operators_at(level))) {
        int op = token;
        token++;
        int push_at = code_length;
        wide = wide_type(r);        // (ARM64: a long long with str x0)
        emit_push();
        wide = 0;
        int push_end = code_length, right = parse_binary_level(level + 1);
        // the right operand is a number or a variable alone (the push, it and nothing else, no label between): an
        // operator takes it directly (binary)
        right_operand_alone(push_at, push_end);
        r = binary(op, r, right);
    }
    return r;
}

// a && b && c, or (with is_or) a || b || c of level-0 operands or of && chains: 1 or 0; the right side is not
// computed when the left one decides
int logical(int is_or) {
    int t = TY_NONE;
    if (is_or) t = logical(0);
    else t = parse_binary_level(0);
    if (!((is_or && is_op("||")) || (!is_or && is_op("&&")))) return t;
    // &&: a 0 decides (jz), the value is 0; ||: a value that is not 0 decides (jnz), the value is 1
    int decides = JUMP_ZERO;
    unsigned decided = 0;
    if (is_or) {
        decides = JUMP_NONZERO;
        decided = 1;
    }
    int ldecided = new_label(), lend = new_label();
    while (1) {
        if (t == TY_NONE) err_here("a function without a value in a condition");
        to_condition(t);
        emit_test();
        emit_jump(decides, ldecided);
        if (!((is_or && is_op("||")) || (!is_or && is_op("&&")))) break;
        token++;
        if (is_or) t = logical(0);
        else t = parse_binary_level(0);
    }
    emit_number(1 - decided);   // none decided: && is 1, || is 0
    emit_jump(JUMP, lend);
    emit_label(ldecided);
    emit_number(decided);
    emit_label(lend);
    return TY_I32;
}

// the expression from token first on (up to token) is the number 0 alone
int zero_from(int first) {
    return token == first + 1 && toks[first].kind == TK_NUMBER && toks[first].value == 0;
}

// b ? x : y: the condition, a jump to y if it is 0, x, a jump to the end, y. Both sides have one type; a number goes
// with int and unsigned, 0 with a pointer, int with unsigned is an unsigned (as in C); else a message (C would
// convert). The labels stand behind the code of x and y: the code taken back by a comparison or a number
// (label_last) never goes over them.
int conditional() {
    int t = logical(1);
    if (!is_op("?")) return t;
    int op = token;
    token++;
    if (t == TY_NONE) err_here("a function without a value as a condition");
    int lelse = new_label(), lend = new_label();
    to_condition(t);
    emit_jump_unless(lelse);
    int x = comma_expr(), x_zero = expr_is_zero;
    expect(":");
    emit_jump(JUMP, lend);
    emit_label(lelse);
    int first = token, y = conditional(), y_zero = zero_from(first);
    // a long long and a number: the number has 32 bits in eax, widened with its sign; on the left its code is behind
    // already (the right side was not known)
    if (wide_type(x) && y == TY_NUMBER) widen_value();
    if (wide_type(y) && x == TY_NUMBER)
        err_name(op, ": a number beside a long long: the number with a cast, (long long)1");
    emit_label(lend);
    if (x == TY_NONE || y == TY_NONE) err_name(op, ": a function without a value on one side");
    if (x == y) return x;
    if (x == TY_N64 && wide_type(y)) return y;
    if (y == TY_N64 && wide_type(x)) return x;
    if (x == TY_NUMBER && !is_pointer(y) && !is_struct_val(y)) return y;
    if (y == TY_NUMBER && !is_pointer(x) && !is_struct_val(x)) return x;
    if (mixed_sign(x, y)) return TY_U32;
    if (is_pointer(x) && y == TY_NUMBER && y_zero) return x;
    if (is_pointer(y) && x == TY_NUMBER && x_zero) return y;
    if ((is_pointer(x) && y == TY_NUMBER) || (is_pointer(y) && x == TY_NUMBER))
        err_name(op, ": a pointer with a number (a pointer goes with 0 only)");
    err_types(op, x, y);
    return x;
}

int expr() {
    int first = token, end = place_end(token), t = 0;
    if (end >= 0 && assign_op_at(end)) {
        // an assignment as a value: a = b = 0, (p = f()) != 0
        t = assignment(1, -1);
        expr_is_zero = 0;
        return t;
    }
    t = conditional();
    expr_is_zero = zero_from(first);
    return t;
}

// The comma operator, where C reads an expression and no list stands (a condition, return, (e), the middle of ?:):
// a, b computes a, then b; the value and the type are those of b (the value of a stays in eax and goes: no code).
// The arguments of a call and the values of an array are lists: their commas part them.
int comma_expr() {
    int t = expr();
    while (is_op(",")) {
        token++;
        t = expr();
    }
    return t;
}

// ---------- statements ----------

// the loops around the code: where continue and break go
struct loop {
    int continue_to, break_to;
};
struct loop *loops = 0;
int loop_count = 0;

void statement();

void push_loop(int top, int end) {
    loops = (struct loop *)ensure_room((char *)loops, loop_count, sizeof(struct loop));
    loops[loop_count].continue_to = top;
    loops[loop_count].break_to = end;
    loop_count++;
}

// a parameter or local: its name (token), type and place in the frame; its number
int add_local(int k, int t, int off) {
    if (find_sym(k) >= 0 || find_typedef(k) >= 0) fail_name(toks[k].line, k, " is a name of the top level");
    if (find_local(k) >= 0) fail_name(toks[k].line, k, " is there already");
    locals = (struct local *)ensure_room((char *)locals, local_count, sizeof(struct local));
    locals[local_count].name = k;
    locals[local_count].type = t;
    locals[local_count].offset = off;
    locals[local_count].live = 1;
    locals[local_count].slots = 0;
    locals[local_count].count = 0;
    locals[local_count].global = -1;
    locals[local_count].dims = 0;
    locals[local_count].ndims = 0;
    local_count++;
    return local_count - 1;
}

// "static int n = 0" in a function (without its ";"), also several and of every type a global has: each a global
// variable (global_declarator: in the data, its value from the start of the program, constants as at the top level)
// with the name of a local of its block (find_sym does not see it); the map has it as a global
void static_declaration(int line) {
    token++;
    int base = parse_base(0);
    while (1) {
        int k = token;
        while (is_op_at(k, "*")) k++;
        if (toks[k].kind == TK_NAME && (find_sym(k) >= 0 || find_typedef(k) >= 0))
            fail_name(toks[k].line, k, " is a name of the top level");
        if (is_op_at(k + 1, "(")) err_here("a function is declared at the top level, not in a function");
        static_now = 1;
        global_declarator(base, line);
        static_now = 0;
        int s = sym_total - 1;
        syms[s].in_function = 1;
        int l = add_local(syms[s].name, syms[s].type, 0);
        locals[l].global = s;
        if (!is_op(",")) return;
        token++;
    }
}

// the locals from number first on live no longer: their block ends
void end_locals(int first) {
    for (int i = first; i < local_count; i++) locals[i].live = 0;
}

// the slot of a local of the same name and type earlier in this function (its block has ended), 0 if there is none
int reuse_local_slot(int k, int t) {
    for (int i = 0; i < local_count; i++) {
        if (locals[i].offset < 0 && locals[i].slots == 0 && locals[i].type == t && toks_same(locals[i].name, k))
            return locals[i].offset;
    }
    return 0;
}

// the slot of word w (bytes 4w .. 4w + 3) of the array of local l, as emit_store_local takes it: on x86 and x64 the
// slots of a block go up with the address, on the others down (local_place)
int block_word(int l, int w) {
    if (intel()) return locals[l].offset + 4 * w;
    return locals[l].offset + 4 * (locals[l].slots - 1 - w);
}

// The values in { } at token of the local array l (name k, type t: int, unsigned, long long, size bytes each) on
// level (as values_in_braces), from element at on, limit elements at most: each expression stored into its element, an
// inner { } a row from a multiple of its size; the number of the elements.
int local_values(int k, int l, int t, int size, int level, int at, int limit) {
    token++;
    int n = 0, row = 1;
    if (values_nd > 1 && level + 1 < values_nd) row = dims_below(values_dims, values_nd, level);
    while (!is_op("}")) {
        if (n >= limit) err_name(k, ": more values than elements");
        if (row > 1 && is_op("{")) {
            n = (n + row - 1) / row * row;
            if (n >= limit) err_name(k, ": more values than elements");
            local_values(k, l, t, size, level + 1, at + n, row);
            n += row;
        } else {
            int r = expr();
            msg_token_start(k);
            check_assign(pointed_to(t), r);
            // a long long: x64 stores it at its first word, ARM64 4 below the place of its second (a64_frame_access)
            int w = at + n;
            if (size == 8 && intel()) w = 2 * (at + n);
            else if (size == 8) w = 2 * (at + n) + 1;
            wide = size == 8;
            emit_store_local(block_word(l, w));
            wide = 0;
            n++;
        }
        if (!is_op(",")) break;
        token++;
    }
    expect("}");
    return n;
}

// a local array or struct (char buf[80], int a[n], long long a[n], struct node s, struct node a[n]; n a constant):
// its slots one behind the other in the frame (a long long, a struct with one: from a multiple of 8), not reused by
// another block. An array with values (int t[] = {1, 2, 3}, char s[] = "abc") gets them at its declaration, each
// time the code comes there: a store of each element (int, unsigned, long long: any expression), of each word of a
// char array (its constants packed as a number). A struct gets its values one by one.
void local_block(int base, int k, int pointers) {
    int t = base, count = 0, d = 0, nd = 0;
    if (is_op("[")) {
        int open_first = is_op_at(token + 1, "]") &&
                     (is_op_at(token + 2, "=") || is_op_at(token + 2, "[") || token + 2 == fp_close);
        if (open_first) token += 2;
        else count = array_size();
        // int m[3][4]: 12 elements, the sizes at the local
        d = parse_more_dims(count);
        nd = dims_n;
        if (open_first) {
            count = values_count_rows(token, dims_inner);
            if (nd > 1) dim_list[d] = count / dims_inner;
        } else count = count * dims_inner;
        if (open_first && !is_op("=")) err_here("an open first size takes values: int m[][2] = {{1, 2}, {3, 4}}");
        if (is_struct_val(base)) t = struct_ptr(struct_of(base));
        else if (base != TY_PCHAR || pointers) t = array_type(base);
    }
    int slots = block_slots(base, count);
    if (pointers) slots = count;
    if (eight_byte_base(base)) local_slots += local_slots % 2;
    local_slots += slots;
    int l = add_local(k, t, -4 * local_slots);
    locals[l].slots = slots;
    locals[l].count = count;
    if (nd > 1) {
        locals[l].dims = d;
        locals[l].ndims = nd;
    }
    if (!is_op("=")) return;
    values_dims = d;
    values_nd = 0;
    if (nd > 1) values_nd = nd;
    if (count == 0 && !is_op_at(token + 1, "{")) {
        // struct p y = x;: a copy of x
        token++;
        emit_frame_address(l);
        emit_push();
        struct_operand(t, k);
        emit_struct_copy(struct_of(t));
        return;
    }
    if (count == 0) err_name(k, ": a struct gets its values one by one (there is no = { ... } for it yet)");
    if (t != TY_PCHAR && !short_pointer(t) && !has_struct(t) && is_op_at(token + 1, "{")) {
        // int, unsigned, long long: any expressions, as in C (int t[2] = {a, b + 1}), each stored into its element,
        // the rest 0
        int size = 4;
        if (t == TY_PI64 || t == TY_PU64) size = 8;
        token++;
        // more dimensions: all 0 first (a row in { } leaves the rest of it 0)
        if (nd > 1) {
            for (int w = 0; w < slots; w++) {
                emit_number(0);
                emit_store_local(block_word(l, w));
            }
        }
        int n = local_values(k, l, t, size, 0, 0, count);
        values_nd = 0;
        if (nd > 1) return;
        for (int w = n * size / 4; w < slots; w++) {
            emit_number(0);
            emit_store_local(block_word(l, w));
        }
        return;
    }
    int start = array_bytes_length;
    array_values(k, t, count);
    values_nd = 0;
    for (int w = 0; w < slots; w++) {
        unsigned v = 0;
        for (int b = 3; b >= 0; b--) {
            int i = start + 4 * w + b;
            v = v << 8;
            if (i < array_bytes_length) v = v | (unsigned)(array_bytes[i] & 255);
        }
        emit_number(v);
        emit_store_local(block_word(l, w));
    }
    array_bytes_length = start;
}

// "int x" or "int x = e" (without its ";"), also several (int x = 1, *p;): new locals, one after the other. A name
// and type a block of this function had before take its slot again (the frame stays small, and the map has one place
// for the name: the debugger shows the right one)
void declaration() {
    int base = parse_base(0);
    while (1) {
        int as_block = is_struct_val(base) || (base == TY_PCHAR && tok_is(token + 1, "[")) ||
                       (array_type(base) != 0 && tok_is(token + 1, "["));
        if (!is_op("*") && as_block) {
            local_block(base, expect_name(), 0);
            if (!is_op(",")) return;
            token++;
            continue;
        }
        int t = declarator_type(base), k = expect_name();
        if (is_op("[")) {
            // an array of pointers (char *names[10]): a word each
            local_block(t, k, 1);
            if (!is_op(",")) return;
            token++;
            continue;
        }
        int has_value = is_op("=");
        if (has_value) {
            token++;
            int r = expr();
            msg_token_start(k);
            check_assign(value_type(t), r);
            emit_narrow(small_size(t), 0);
        } else if (small_size(t)) {
            // a char, a short without a value: 0 (a store through &c changes only its low bytes)
            emit_number(0);
            has_value = 1;
        }
        int off = reuse_local_slot(k, t);
        if (off == 0 && wide_type(t)) {
            // a long long: two slots, on a multiple of 8
            local_slots += 2 + local_slots % 2;
            off = -4 * local_slots;
        } else if (off == 0) {
            local_slots++;
            off = -4 * local_slots;
        }
        int l = add_local(k, t, off);
        wide = wide_type(t);
        if (has_value) emit_store_local(locals[l].offset);
        wide = 0;
        if (!is_op(",")) return;
        token++;
    }
}

// local i has the name and place of a local before it: the map has it already
int local_already_in_map(int i) {
    for (int j = 0; j < i; j++) {
        if (locals[j].offset == locals[i].offset && toks_same(locals[j].name, locals[i].name)) return 1;
    }
    return 0;
}

// x += e: the token at token is one of += -= *= /= %= &= |= ^= <<= >>=
int is_compound() {
    if (toks[token].kind != TK_OP) return 0;
    int n = toks[token].length;
    if (n < 2 || pool[toks[token].start + n - 1] != '=') return 0;
    return n == 3 || char_in(pool[toks[token].start], "+-*/%&|^");
}

// x++, x--, x += n (also -=, &=, |=, ^=, and p++ of a pointer) of a variable x on x86 and x64, its load from load_at
// on (the fixups of a global from fixups_at on), the operation from op_at on: is the operation op eax, n (83 /r n8 or
// 05 + 8r n32; r 0 add, 1 or, 4 and, 5 sub, 6 xor), the three go back and one operation on x in memory comes instead:
// inc or dec for 1, else <op> [x], n. 1 when done (then no store). On x64 a global only with inc and dec: its place
// relative to rip counts from the end of the place, a number behind it would move it.
int operate_in_memory(int load_at, int fixups_at, int op_at, int l, int s) {
    if (!intel() || label_last > load_at) return 0;
    int n = code_length - op_at, a = program_code[op_at] & 255, b = program_code[op_at + 1] & 255, r = -1;
    if (n == 3 && a == 0x83 && (b & 0xC7) == 0xC0) r = (b >> 3) & 7;
    else if (n == 5 && (a & 0xC7) == 0x05) r = (a >> 3) & 7;
    if (r != 0 && r != 1 && r != 4 && r != 5 && r != 6) return 0;
    int first = 2;                          // the number: 83 C0+8r n8 (from byte 2), 05+8r n32 (from byte 1)
    if (n == 5) first = 1;
    unsigned v = 0;
    for (int i = n - 1; i >= first; i--) v = (v << 8) + (unsigned)(program_code[op_at + i] & 255);
    int one = n == 3 && v == 1 && (r == 0 || r == 5);
    if (x64() && l < 0 && !one) return 0;
    take_back(load_at);
    fixup_count = fixups_at;
    if (one) r = r / 5;                     // inc is FF /0, dec FF /1
    const char *op = "83";
    if (one) op = "FF";
    else if (n == 5) op = "81";
    emit_mem_var(op, r, l, s);
    if (n == 5) emit_u32(v);
    else if (!one) emit_byte((int)v);
    return 1;
}

// the token behind the ( or [ at token i and the ) or ] that closes it
int closing_end(int i) {
    int depth = 0;
    while (toks[i].kind != TK_EOF) {
        if (tok_is(i, "(") || tok_is(i, "[")) depth++;
        else if (tok_is(i, ")") || tok_is(i, "]")) depth--;
        i++;
        if (depth == 0) return i;
    }
    return i;
}

// the token behind a place that starts at token i: a name or (...), then [...], .name, ->name, with * in front
// (*p, *p++, *(p + 1)); the lookahead of an assignment as a value (expr) and of x++ (primary). -1: no place
int place_end(int i) {
    int star = 0;
    while (tok_is(i, "*")) {
        i++;
        star = 1;
    }
    if (toks[i].kind == TK_NAME) i++;
    else if (tok_is(i, "(")) i = closing_end(i);
    else return -1;
    while (1) {
        if (tok_is(i, "[")) i = closing_end(i);
        else if ((tok_is(i, ".") || tok_is(i, "->")) && toks[i + 1].kind == TK_NAME) i += 2;
        else if (star && (tok_is(i, "++") || tok_is(i, "--"))) i++;        // *p++: the place is *(p++)
        else return i;
    }
}

// the token k is = or one of += -= ... (is_compound at k)
int assign_op_at(int k) {
    int was = token;
    token = k;
    int r = is_op("=") || is_compound();
    token = was;
    return r;
}

// the value of an assignment, its new value in eax after the store: of x++ and x-- (post its token) the old one (the
// step back), of a char element the byte that was stored, of a short element its 2 bytes
void value_after(int t, int size, int post) {
    wide = wide_type(t);
    if (post >= 0) {
        int c = '-';
        if (tok_is(post, "--")) c = '+';
        if (is_pointer(t) && t != TY_PCHAR) emit_operator_number(c, 1, (unsigned)element_size(t));
        else if (c == '-') emit_decrement();
        else emit_increment();
    } else if (size == 1) emit_operator_number('&', 0, 255);
    else if (size == 2) emit_operator_number('&', 0, 0xFFFF);
    else if (size == 3) {
        // a short: its 16 bits with their sign
        emit_operator_number('<', 0, 16);
        emit_operator_number('>', 1, 16);
    }
    wide = 0;
}

// An assignment: x = e, x += e, x++, x--, ++x (pre_op: the token of the ++ or -- in front, else -1), where x is a
// variable, an element p[i], a field p->f or *p (also (*p)++, *p++). as_value: an assignment in an expression
// (a = b = 0, if ((p = f()) != 0), p[n++] = c), its value then in eax: the new one, of x++ and x-- the old one;
// else a statement (no value; on x86 x++ may be an inc in memory), which may also be a call. The type of the place.
// a struct place t (its address on the stack; k its first token) = a struct (B6): the copy; no value
int struct_assign(int t, int k, int as_value, int pre_op) {
    if (as_value || pre_op >= 0 || !is_op("=")) err_here("a struct is assigned with = alone, as a statement: a = b;");
    token++;
    struct_operand(t, k);
    if (is_op("=")) err_here("a struct is assigned with = alone, as a statement: a = b;");
    emit_struct_copy(struct_of(t));
    return TY_NONE;
}

int assignment(int as_value, int pre_op) {
    int t = TY_NONE;    // the type of the place that is assigned
    int size = 0;       // an element p[i], a field p->f: its size (the pointer and the index are on the stack); else 0
    int fields = 0;     // the place has a field or a *: the message names it by its tokens, to end
    int end = 0, k = token, l = -1, s = -1;
    if (is_op("*") || (is_op("(") && tok_is(token + 1, "*"))) {
        // *p, (*p): as p[0]
        int paren = is_op("(");
        if (paren) token++;
        struct_place_ok = 1;
        t = dereference();
        struct_place_ok = 0;
        if (paren) expect(")");
        if (is_struct_val(t)) {
            // *p = *q of a struct
            chain_address();
            emit_push();
            return struct_assign(t, k, as_value, pre_op);
        }
        if (is_func_ptr(t) && paren && is_op("(")) {
            // (*f)(x), (*p->f)(x) as a statement
            if (as_value || pre_op >= 0) err_here("a call is no variable: a variable is assigned");
            postfix(k, t, 0);
            return TY_NONE;
        }
        size = chain_size;
        fields = 1;
        end = token;
        emit_push();
    } else if (is_op("(")) {
        // (p + 1)->f, (p + 1)[i]: the place of the chain behind a value in parentheses
        t = paren_postfix(1);
        if (chain_call && chain_size == 0) {
            // (*f)(x) as a statement
            if (as_value || pre_op >= 0) err_here("a call is no variable: a variable is assigned");
            return TY_NONE;
        }
        size = chain_size;
        fields = 1;
        end = chain_end;
        if (size == 0) err_here("a value in parentheses is assigned through its chain: (p + 1)->field, (p + 1)[i]");
        if (is_struct_val(t)) {
            chain_address();
            emit_push();
            return struct_assign(t, k, as_value, pre_op);
        }
        emit_push();
    } else {
        // va_start(ap, n); va_end(ap); as a statement
        if (va_word(token) && !as_value && pre_op < 0) {
            va_builtin();
            return TY_NONE;
        }
        k = expect_name();
        l = find_variable(k);
        if (l < 0) {
            s = variable_sym(k);
            if (s < 0) fail_name(toks[k].line, k, " is not known");
        }
        if (is_op("(") && l < 0 && is_function(s)) {
            if (as_value || pre_op >= 0) err_name(k, " is a function: a variable is assigned");
            call_func(s);
            return TY_NONE;
        }
        if (is_op("(")) {
            // f(x) through a pointer to a function f
            int v = 0;
            if (l >= 0) v = locals[l].type;
            else if (syms[s].kind == SK_GLOBAL) v = syms[s].type;
            if (!is_func_ptr(v)) err_name(k, " is no function");
        }
        if (is_op("[") || is_op(".") || is_op("->") || is_op("(")) {
            t = postfix(k, emit_name(k, l, s), 1);
            if (chain_call && chain_size == 0) {
                // the chain ends with a call through a pointer (ops[i](a, b), p->f(x)): a statement
                if (as_value || pre_op >= 0) err_here("a call is no variable: a variable is assigned");
                if (!is_op(";") && !is_op(")") && !is_op(",")) err_here("\";\" expected behind the call");
                return TY_NONE;
            }
            size = chain_size;
            fields = chain_fields;
            end = chain_end;
            if (size > 0 && is_struct_val(t)) {
                // a[i] = x, p[i] = *q of a struct
                chain_address();
                emit_push();
                return struct_assign(t, k, as_value, pre_op);
            }
            if (size == 0 || is_struct_val(t))
                err_here("a struct or an array cannot be assigned: its fields or elements can");
            emit_push();
        } else if (l >= 0 && locals[l].slots > 0 && locals[l].count == 0 && is_struct_val(locals[l].type)) {
            // a = b of a local struct
            emit_frame_address(l);
            emit_push();
            return struct_assign(locals[l].type, k, as_value, pre_op);
        } else if (l >= 0 && locals[l].slots > 0)
            err_here("a struct or an array cannot be assigned: its fields or elements can");
        else if (l < 0 && syms[s].kind == SK_ARRAY && is_struct_val(syms[s].type)) {
            // g = x of a global struct
            emit_address(s);
            emit_push();
            return struct_assign(syms[s].type, k, as_value, pre_op);
        } else if (l >= 0) t = locals[l].type;
        else if (syms[s].kind == SK_GLOBAL) t = syms[s].type;
        else err_name(k, " cannot be assigned (a constant, an array or a function)");
    }
    // a variable of 1 or 2 bytes: an int, narrowed at its store
    int small = 0;
    if (size == 0) small = small_size(t);
    t = value_type(t);
    int r = TY_NONE, load_at = -1, fixups_at = 0, op_at = 0, post = -1;
    if (pre_op < 0 && is_op("=")) {
        token++;
        r = expr();
    } else if (pre_op >= 0 || is_compound() || is_op("++") || is_op("--")) {
        // the old value, the operation, the new value back
        int op = pre_op;
        if (op < 0) {
            op = token;
            token++;
            if (tok_is(op, "++") || tok_is(op, "--")) post = op;
        }
        if (size > 0) emit_element_peek(size);
        else {
            load_at = code_length;
            fixups_at = fixup_count;
            emit_name(k, l, s);
            op_at = code_length;
        }
        r = t;
        // p++ of an int *, unsigned *, struct name *: on by one element
        wide = wide_type(t);
        if ((tok_is(op, "++") || tok_is(op, "--")) && is_pointer(t) && t != TY_PCHAR)
            emit_operator_number(pool[toks[op].start], 1, (unsigned)element_size(t));
        else if (tok_is(op, "++")) emit_increment();
        else if (tok_is(op, "--")) emit_decrement();
        else {
            int push_at = code_length;
            emit_push();
            wide = 0;
            int push_end = code_length, right = expr();
            // x += n, x += y with a number or a variable alone: as in parse_binary_level
            right_operand_alone(push_at, push_end);
            r = binary(op, t, right);
        }
    } else err_here("\"=\" expected");
    wide = 0;
    msg_token_start(k);
    if (fields) {
        for (int i = k + 1; i < end; i++) msg_token(i);
    } else if (size > 0) msg_str("[...]");
    check_assign(t, r);
    if (size > 0) {
        emit_element_store(size);
        if (as_value) value_after(t, size, post);
        return t;
    }
    wide = wide_type(t);
    if (!as_value && load_at >= 0 && !small && operate_in_memory(load_at, fixups_at, op_at, l, s)) {
        wide = 0;
        return t;
    }
    emit_narrow(small, 0);
    if (l >= 0) emit_store_local(locals[l].offset);
    else emit_global(s, 1);
    wide = 0;
    if (as_value) value_after(t, 0, post);
    // the value of c = e, c++ of a char, a short: as a load of it gives it
    if (as_value && (post >= 0 || small == 3)) emit_narrow(small, 1);
    return t;
}

// A simple statement (without its ";"): a declaration, a call, or an assignment (x = e, x += e, x++, ++x)
void simple_statement() {
    if (is_type_word()) {
        declaration();
        return;
    }
    if (is_op("++") || is_op("--")) {
        token++;
        assignment(0, token - 1);
        return;
    }
    assignment(0, -1);
}

// "(e)" of if and while: the code that jumps to lfalse if the value is 0
void paren_condition(int lfalse) {
    expect("(");
    int t = comma_expr();
    if (t == TY_NONE) err_here("a function without a value as a condition");
    expect(")");
    to_condition(t);
    emit_jump_unless(lfalse);
}

// { statements }: the locals of the block live to its end
void block() {
    expect("{");
    int first = local_count;
    while (!is_op("}")) {
        if (toks[token].kind == TK_EOF) err_here("\"}\" expected");
        statement();
    }
    token++;
    end_locals(first);
}

// for (init; condition; step) body. The code: init, a jump to the condition, the step, the condition, the body, a
// jump back to the step. The condition is read after the step (its tokens are read twice), so the loop goes back
// only once a round: the debugger stops once in the line of the for. continue goes on with the step. The init and
// the step are lists of statements with commas between them (i = 0, j = n; i++, j--), the init also a declaration
// (whose commas are its declarators); the step has no declaration.
void for_statements(int init) {
    int first = token;
    while (1) {
        if (is_type_word() && !init) err_here("a declaration stands in the init of a for, not in its step");
        if (is_type_word() && token != first)
            err_here("a declaration stands first in the init of a for: for (int i = 0, j = 0; ...)");
        simple_statement();
        if (!is_op(",")) return;
        token++;
    }
}

void for_loop() {
    token++;
    expect("(");
    int first = local_count;
    if (!is_op(";")) for_statements(1);
    expect(";");
    int lstep = new_label(), ltest = new_label(), lend = new_label();
    // the condition is read twice: now only its tokens (to the ";"), its code behind the step
    int test = token;
    while (!is_op(";")) {
        if (toks[token].kind == TK_EOF) err_here("\";\" expected");
        token++;
    }
    token++;
    emit_jump(JUMP, ltest);
    emit_label(lstep);
    if (!is_op(")")) for_statements(0);
    expect(")");
    int body = token;
    token = test;
    emit_label(ltest);
    if (!is_op(";")) {
        int t = comma_expr();
        if (t == TY_NONE) err_here("a function without a value as a condition");
        to_condition(t);
        emit_jump_unless(lend);
    }
    expect(";");
    token = body;
    push_loop(lstep, lend);
    statement();
    loop_count--;
    emit_jump(JUMP, lstep);
    emit_label(lend);
    end_locals(first);
}

// the switch statements around the code: the place of the hidden local, their cases (cases[first] on), the next case
// the body reaches, the label of default (-1: none)
struct switch_info {
    int local, first, next, default_label;
};
struct switch_info *switches = 0;
int switch_count = 0;

// a case of a switch: its value, its label
struct case_label {
    int value, label;
};
struct case_label *cases = 0;
int case_count = 0;

// the cases of switch sw in its body from the "{" at token k: their values (no two the same), a label each, and the
// label of default; the cases of a switch inside it are its own and are skipped
void scan_cases(int sw, int k) {
    int depth = 0;
    while (1) {
        if (toks[k].kind == TK_OP && tok_is(k, "{")) depth++;
        else if (toks[k].kind == TK_OP && tok_is(k, "}")) {
            depth--;
            if (depth == 0) return;
        } else if (toks[k].kind == TK_EOF) return;
        else if (toks[k].kind == TK_NAME && tok_is(k, "switch")) {
            // to the end of its body: the parentheses, then the braces
            int d = 0;
            k++;
            while (toks[k].kind != TK_EOF && (d > 0 || !tok_is(k, "{"))) {
                if (tok_is(k, "(")) d++;
                else if (tok_is(k, ")")) d--;
                else if (d == 0 && tok_is(k, ";")) break;      // no body: switch (e) without "{" (an error later)
                k++;
            }
            if (tok_is(k, "{")) {
                d = 0;
                while (1) {
                    if (tok_is(k, "{")) d++;
                    else if (tok_is(k, "}")) d--;
                    if (d == 0 || toks[k].kind == TK_EOF) break;
                    k++;
                }
            }
        } else if (toks[k].kind == TK_NAME && tok_is(k, "case")) {
            token = k + 1;
            int v = const_expr();
            for (int i = switches[sw].first; i < case_count; i++) {
                if (cases[i].value == v) {
                    msg_start();
                    msg_str("case ");
                    msg_number(v);
                    msg_str(" is there twice");
                    fail(toks[k].line, message);
                }
            }
            cases = (struct case_label *)ensure_room((char *)cases, case_count, sizeof(struct case_label));
            cases[case_count].value = v;
            cases[case_count].label = new_label();
            case_count++;
            k = token - 1;
        } else if (toks[k].kind == TK_NAME && tok_is(k, "default")) {
            if (switches[sw].default_label >= 0) fail_name(toks[k].line, k, " is there twice in a switch");
            switches[sw].default_label = new_label();
        }
        k++;
    }
}

// switch (e) { case K: ... default: ... }: e (int or unsigned) into a hidden local, then the comparisons with the
// values of the cases, read before the body (its tokens are read twice, as the condition of for): a jump to the case
// of the same value, else to default or behind the switch. The comparisons are code of the line of the switch: the
// debugger goes from there to the statement of the case. break goes behind the switch, continue to the loop around it.
void switch_statement() {
    int k = token;
    token++;
    expect("(");
    int t = comma_expr();
    if (t != TY_I32 && t != TY_U32 && t != TY_NUMBER) err_type(k, " takes an int or an unsigned, not ", t, "");
    expect(")");
    if (!is_op("{")) err_here("\"{\" expected: switch (e) { case 1: ... }");
    local_slots++;
    int off = -4 * local_slots;
    emit_store_local(off);
    switches = (struct switch_info *)ensure_room((char *)switches, switch_count, sizeof(struct switch_info));
    int sw = switch_count;
    switch_count++;
    switches[sw].local = off;
    switches[sw].first = case_count;
    switches[sw].next = case_count;
    switches[sw].default_label = -1;
    int body = token;
    scan_cases(sw, body);
    token = body;
    int lend = new_label();
    for (int i = switches[sw].first; i < case_count; i++) {
        emit_load_local(off);
        emit_compare_number(CC_NOT_EQUAL, (unsigned)cases[i].value);
        emit_jump_unless(cases[i].label);
    }
    if (switches[sw].default_label >= 0) emit_jump(JUMP, switches[sw].default_label);
    else emit_jump(JUMP, lend);
    int around = -1;    // continue: the loop around the switch
    if (loop_count > 0) around = loops[loop_count - 1].continue_to;
    push_loop(around, lend);
    block();
    loop_count--;
    case_count = switches[sw].first;
    switch_count--;
    emit_label(lend);
}

// case K: or default: in the body of a switch, then the statement behind it (a label stands before a statement)
void case_label() {
    int k = token;
    if (switch_count == 0) err_name(k, " outside a switch");
    int sw = switch_count - 1;
    token++;
    if (tok_is(k, "case")) {
        const_expr();
        emit_label(cases[switches[sw].next].label);
        switches[sw].next++;
    } else emit_label(switches[sw].default_label);
    expect(":");
    if (is_type_word()) err_here("a declaration does not follow a label: case 1: { int x = e; ... }");
    if (is_op("}")) err_here("a statement after the label (break;)");
    statement();
}

// do body while (condition); The code: the top, the body, the condition (continue goes there: in the line of the
// while, so the debugger stops once a round there), a jump out if it is 0, a jump back to the top.
void do_loop() {
    token++;
    if (is_type_word()) err_here("a declaration stands in a block: do { int x = e; ... } while (...);");
    int ltop = new_label(), ltest = new_label(), lend = new_label();
    emit_label(ltop);
    push_loop(ltest, lend);
    statement();
    loop_count--;
    if (!is_word("while")) err_here("\"while\" expected (do ... while (condition);)");
    mark_line(toks[token].line);
    token++;
    emit_label(ltest);
    paren_condition(lend);
    emit_jump(JUMP, ltop);
    emit_label(lend);
    expect(";");
}

// The labels of goto in the function: the name (its token), the label of the code, the token where the label stands
// (-1: only named by a goto so far: the first one at goto_used). Names of their own, as in C: a label may have the
// name of a variable.
int *goto_names = 0, *goto_labels = 0, *goto_places = 0, *goto_used = 0, goto_count = 0;

// the label of the code for the name k: a goto to it (place -1), or the label itself standing at token place
int goto_label(int k, int place) {
    int i = 0;
    while (i < goto_count && !toks_same(goto_names[i], k)) i++;
    if (i == goto_count) {
        goto_names = ensure_room_int(goto_names, i);
        goto_labels = ensure_room_int(goto_labels, i);
        goto_places = ensure_room_int(goto_places, i);
        goto_used = ensure_room_int(goto_used, i);
        goto_names[i] = k;
        goto_labels[i] = new_label();
        goto_places[i] = -1;
        goto_used[i] = k;
        goto_count++;
    }
    if (place >= 0) {
        if (goto_places[i] >= 0) err_name(k, ": the label is there twice in the function");
        goto_places[i] = place;
    }
    return goto_labels[i];
}

// at the end of a function: each goto has its label in it
void goto_check() {
    for (int i = 0; i < goto_count; i++) {
        int k = goto_used[i];
        if (goto_places[i] < 0) fail_name(toks[k].line, k, ": goto to a label the function has not");
    }
}

void statement() {
    if (toks[token].kind == TK_PRAGMA) err_here("#pragma import stands at the top level, not in a function");
    if (toks[token].kind == TK_EXPORT) err_here("#pragma export stands at the top level, above a function");
    if (is_word("static")) {
        // no code (its value is in the data): no line for the debugger
        static_declaration(toks[token].line);
        expect(";");
        return;
    }
    if (is_word("typedef")) err_here("typedef stands at the top level, not in a function");
    // a case label has no code: the line of the statement behind it is where the debugger stops
    if (!is_word("case") && !is_word("default")) mark_line(toks[token].line);
    if (is_op("{")) block();
    else if (is_op(";")) token++;
    else if (is_word("if")) {
        token++;
        int lelse = new_label();
        paren_condition(lelse);
        statement();
        if (is_word("else")) {
            token++;
            int lend = new_label();
            emit_jump(JUMP, lend);
            emit_label(lelse);
            statement();
            emit_label(lend);
        } else emit_label(lelse);
    } else if (is_word("while")) {
        token++;
        int ltop = new_label(), lend = new_label();
        emit_label(ltop);
        paren_condition(lend);
        push_loop(ltop, lend);
        statement();
        loop_count--;
        emit_jump(JUMP, ltop);
        emit_label(lend);
    } else if (is_word("for")) for_loop();
    else if (is_word("do")) do_loop();
    else if (is_word("switch")) switch_statement();
    else if (is_word("case") || is_word("default")) case_label();
    else if (is_word("break") || is_word("continue")) {
        // a switch has no continue (-1): it is the one of the loop around it
        if (is_word("break") && loop_count == 0) err_name(token, " outside a loop or switch");
        if (is_word("continue") && (loop_count == 0 || loops[loop_count - 1].continue_to < 0))
            err_name(token, " outside a loop");
        if (is_word("break")) emit_jump(JUMP, loops[loop_count - 1].break_to);
        else emit_jump(JUMP, loops[loop_count - 1].continue_to);
        token++;
        expect(";");
    } else if (is_word("return")) {
        token++;
        int f = current_function;
        if (is_op(";")) {
            if (syms[f].type != TY_NONE) err_type(syms[f].name, " returns a value (", syms[f].type, "): return x;");
        } else {
            if (syms[f].type == TY_NONE) err_name(syms[f].name, " has no value (it is void)");
            if (is_struct_val(syms[f].type)) {
                // return x; of a struct: a copy into the caller's block, its address the value
                emit_load_local(ret_place);
                emit_push();
                struct_operand(syms[f].type, syms[f].name);
                emit_struct_copy(struct_of(syms[f].type));
                emit_load_local(ret_place);
                epilogue();
                expect(";");
                return;
            }
            int t = comma_expr();
            msg_start();
            msg_str("return");
            check_assign(value_type(syms[f].type), t);
            emit_narrow(small_size(syms[f].type), 1);
        }
        epilogue();
        expect(";");
    } else if (is_word("goto")) {
        // a jump to a label of the function, forward or back (the code of each target jumps there as in a loop)
        token++;
        int k = expect_name();
        emit_jump(JUMP, goto_label(k, -1));
        expect(";");
    } else if (toks[token].kind == TK_NAME && is_op_at(token + 1, ":")) {
        // a label of goto, in front of a statement (as C99 wants it: end: ; or end: return 0;)
        int k = token;
        emit_label(goto_label(k, k));
        token += 2;
        if (is_op("}")) err_here("a label stands in front of a statement: end: ;");
        statement();
    } else {
        // the comma operator in a statement (a = 1, b = 2; i++, j--;): each part a statement, as in the step of a for
        int is_decl = is_type_word();
        simple_statement();
        while (!is_decl && is_op(",")) {
            token++;
            if (is_type_word()) err_here("a declaration stands at the start of a statement, not behind a comma");
            simple_statement();
        }
        expect(";");
    }
}

// ---------- functions and their frame; the second pass ----------
// A function: its frame, its parameters, its body. The second pass translates the functions in their order.
// A parameter has a positive place in the frame (8 + 4n behind ebp, the last one nearest), a local a negative one.

// the head of a function as bytes, while its end is made
char *wasm_head = 0;

// The end of function s (its code from start on): the end of the loop, then its head in front of it: the locals $pc,
// $a, $b, $c, $fp, the loop, a block for the start and one for each label, the br_table by $pc. The labels and the
// depths of the brs in it are known now: put in.
void wasm_function_end(int s, int start) {
    int k = wasm_pieces;
    emit_hex_bytes("0B 00 0B");                     // end (of the loop); unreachable; end (of the function)
    int at = code_length;
    emit_hex_bytes("01 05 7F 03 40");               // 5 locals of i32; loop
    for (int i = 0; i <= k; i++) emit_hex_bytes("02 40");     // block
    emit_hex_bytes("20 00 0E");                     // local.get $pc; br_table 0 1 .. k, k
    wasm_uleb((unsigned)(k + 1));
    for (int i = 0; i <= k; i++) wasm_uleb((unsigned)i);
    wasm_uleb((unsigned)k);
    emit_byte(0x0B);                                // end (the block of the start)
    int shift = code_length - at;
    wasm_head = grow_bytes(wasm_head, shift);
    for (int i = 0; i < shift; i++) wasm_head[i] = program_code[at + i];
    code_length = at;
    for (int i = code_length - 1; i >= start; i--) program_code[i + shift] = program_code[i];
    for (int i = 0; i < shift; i++) program_code[start + i] = wasm_head[i];
    code_length += shift;
    for (int i = 0; i < label_count; i++) {
        if (label_offset[i] >= start) label_offset[i] += shift;
    }
    for (int i = 0; i < map_count; i++) map_entries[i].offset += shift;
    // the labels and the depths into the code, the other fixups stay for layout_wasm
    int kept = 0;
    for (int i = 0; i < fixup_count; i++) {
        if (fixups[i].offset >= start) fixups[i].offset += shift;
        int p = fixups[i].offset;
        if (p >= start && fixups[i].kind == FX_LABEL)
            wasm_put_leb5(program_code, p, (unsigned)wasm_label_piece[fixups[i].target]);
        else if (p >= start && fixups[i].kind == FX_DEPTH)
            wasm_put_leb5(program_code, p, (unsigned)(k - fixups[i].target));
        else {
            fixups[kept].offset = p;
            fixups[kept].kind = fixups[i].kind;
            fixups[kept].target = fixups[i].target;
            kept++;
        }
    }
    fixup_count = kept;
    wasm_add_func(s, start);
}

// The end of function s (it starts at start): its literals in front of it, at a multiple of 4 (the function then
// too, as call0 wants it); its code, its labels, its fixups and its lines move behind them; each l32r gets the
// offset of its literal (back from its place rounded up to a multiple of 4, in words).
void xtensa_function_end(int s, int start) {
    int pad = (4 - (start & 3)) & 3, shift = pad + 4 * lit_count;
    // (the room grows as emit_byte makes it grow: at each power of 2)
    for (int i = code_length; i < code_length + shift; i++) program_code = ensure_room_byte(program_code, i);
    for (int i = code_length - 1; i >= start; i--) program_code[i + shift] = program_code[i];
    for (int i = 0; i < shift; i++) program_code[start + i] = 0;
    code_length += shift;
    for (int i = 0; i < label_count; i++) {
        if (label_offset[i] >= start) label_offset[i] += shift;
    }
    for (int i = 0; i < fixup_count; i++) {
        if (fixups[i].offset >= start) fixups[i].offset += shift;
    }
    for (int i = 0; i < map_count; i++) map_entries[i].offset += shift;
    syms[s].offset += shift;
    int lits_at = start + pad;
    for (int i = 0; i < lit_count; i++) {
        int at = lits_at + 4 * i;
        if (lits[i].kind >= 0) {
            int keep = code_length;
            code_length = at;
            add_fixup(lits[i].kind, lits[i].word);
            code_length = keep;
        } else {
            unsigned w = (unsigned)lits[i].word;
            for (int b = 0; b < 4; b++) {
                program_code[at + b] = (int)(w & 255);
                w >>= 8;
            }
        }
    }
    for (int i = 0; i < lit_use_count; i++) {
        int p = lit_uses[i].at + shift;
        int imm = ((lits_at + 4 * lit_uses[i].index - ((p + 3) & ~3)) >> 2) & 0xFFFF;
        program_code[p + 1] = imm & 255;
        program_code[p + 2] = imm >> 8;
    }
    lit_count = 0;
    lit_use_count = 0;
}

// the function with a body named name, or -1
int function_of(const char *name) {
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_FUNC && syms[i].body >= 0 && tok_is(syms[i].name, name)) return i;
    }
    return -1;
}

// main has the parameters int argc, char **argv
int main_has_args(int m) {
    int p = syms[m].first_param;
    return syms[m].param_count == 2 && param_types[p] == TY_I32 && param_types[p + 1] == TY_PCHAR + TY_DEEP;
}

// at the start of main: the address of each string that is the value of a pointer of the top level into its place
// (add_pointer_value), as names[i] = "..." stores it
void emit_pointer_values() {
    for (int i = 0; i < pointer_value_count; i++) {
        emit_address(pointer_values[i].sym);
        emit_push();
        emit_number((unsigned)pointer_values[i].index);
        emit_push();
        int k = pointer_values[i].string;
        if (toks[k].kind == TK_NAME) function_value(k, find_sym(k));
        else {
            strs = (struct str *)ensure_room((char *)strs, string_count, sizeof(struct str));
            strs[string_count].token = k;
            string_count++;
            emit_string_address(string_count - 1);
        }
        emit_element_store(4);
    }
}

void compile_function() {
    int line = toks[token].line;
    struct_value_ok = 1;
    parse_type(1);
    struct_value_ok = 0;
    skip_stdcall();
    int s = find_sym(expect_name());
    current_function = s;
    local_count = 0;
    local_slots = 0;
    loop_count = 0;
    map_count = 0;
    // the first statement gets a line record, also when it stands in the line of the head
    map_last_line = line - 1;
    syms[s].offset = code_length;
    int start = code_length, most = type_words_in_body(token);
    // a function Windows calls on ARM64: its arguments from the registers onto the stack, in front of the frame
    a64_callback_room = -1;
    if (syms[s].callback && arm64()) a64_callback_entry(s);
    // on Windows on ARM with 32 bits: r0 .. r3 onto the stack in front of the frame (below the fifth argument, the
    // first one nearest, as __stdcall pushes them), a slot for r5 (Windows wants it back; thumb_libc_call changes it)
    thumb_callback = syms[s].callback && windows_arm();
    if (thumb_callback) {
        thumb(0xB40F);                                  // push {r0, r1, r2, r3}
        most += 1;
        local_slots = 1;
    }
    // a function Windows calls on x64: two slots for rbx first (Windows wants it back; x64_call changes it)
    callback_x64 = syms[s].callback && x64();
    if (callback_x64 && wide_type(syms[s].type)) callback_x64 = 2;
    if (callback_x64) {
        most += 2;
        local_slots = 2;
    }
    // int main(int argc, char **argv): the start passes nothing, the two are locals of its frame (below)
    int args_of_main = tok_is(syms[s].name, "main") && syms[s].param_count == 2;
    if (args_of_main) most += 2;
    // a struct as a parameter: a block for its copy (and a slot to align one of 8 bytes)
    for (int i = 0; i < syms[s].param_count; i++) {
        int pt = param_types[syms[s].first_param + i];
        if (is_struct_val(pt)) most += sdefs[struct_of(pt)].words + 1;
    }
    emit_frame(most);
    probe_stack(most);
    if (thumb_callback) thumb(0x603D);                  // str r5, [r7, #0]
    if (callback_x64) {
        // the first four arguments come in rcx, rdx, r8, r9: into the 32 bytes Windows leaves for them above the
        // return address, the places of the parameters of cBelle (the first one at rbp + 16)
        emit_hex_bytes("48 89 4D 10 48 89 55 18");        // mov [rbp + 16], rcx; mov [rbp + 24], rdx
        emit_hex_bytes("4C 89 45 20 4C 89 4D 28");        // mov [rbp + 32], r8; mov [rbp + 40], r9
        emit_hex_bytes("48 89 5D F8");                    // mov [rbp - 8], rbx
    }
    // the parameters, above the saved frame pointer and the return address: the last one nearest (__stdcall: the
    // first one, as Windows pushes them; the function takes them off: ret 4 n)
    expect("(");
    int np = syms[s].param_count;
    // a struct as the value: the caller's block for it is the last argument, nearest (ret_place)
    int nps = np;
    if (is_struct_val(syms[s].type)) nps++;
    ret_place = 8;
    ret_pop = 0;
    if (syms[s].callback && target == TARGET_WINDOWS) ret_pop = 4 * np;
    if (is_word("void")) token++;
    for (int i = 0; i < np; i++) {
        if (i > 0) expect(",");
        struct_value_ok = 1;
        parse_type(0);
        struct_value_ok = 0;
        if (toks[token].kind != TK_NAME) err_here("a parameter of a function with a body needs a name");
        int place = 8 + 4 * (nps - 1 - i);
        if (syms[s].callback) place = 8 + 4 * i;
        if (args_of_main) {
            local_slots++;
            place = -4 * local_slots;
        }
        int l = add_local(expect_name(), param_types[syms[s].first_param + i], place);
        if (is_op("[")) {
            // int m[][4]: a pointer with the sizes behind the first one (the first one does not count)
            int first = 1;
            if (is_op_at(token + 1, "]")) token += 2;
            else first = array_size();
            int d = parse_more_dims(first);
            if (dims_n > 1) {
                locals[l].dims = d;
                locals[l].ndims = dims_n;
            }
        }
    }
    // the arguments of ... lie above the parameters (call_varargs); va_start finds them
    if (syms[s].varargs) {
        expect(",");
        expect("...");
    }
    expect(")");
    if (args_of_main) {
        // argv = con_main_args(&argc)
        emit_frame_address(local_count - 2);
        emit_push();
        emit_call(function_of("con_main_args"), 1);
        emit_store_local(locals[local_count - 1].offset);
    }
    // a struct parameter: the caller passes its address; the function copies it into a block of its own (C passes a
    // copy), which the name is from here on
    for (int i = 0; i < np; i++) {
        if (!is_struct_val(locals[i].type)) continue;
        int n = struct_of(locals[i].type), from = locals[i].offset;
        if (eight_byte_base(locals[i].type)) local_slots += local_slots % 2;
        local_slots += sdefs[n].words;
        locals[i].offset = -4 * local_slots;
        locals[i].slots = sdefs[n].words;
        emit_frame_address(i);
        emit_push();
        emit_load_local(from);
        emit_struct_copy(n);
    }
    // a char or short parameter: the int of the caller narrowed, as a store does it
    for (int i = 0; i < np; i++) {
        int small = small_size(locals[i].type);
        if (small) {
            emit_load_local(locals[i].offset);
            emit_narrow(small, 0);
            emit_store_local(locals[i].offset);
        }
    }
    if (tok_is(syms[s].name, "main")) emit_pointer_values();
    goto_count = 0;
    block();
    goto_check();
    // the end of the function has the line of its "}" for the debugger: a step over the last statement stops there
    // before the function returns (after main: before the program ends), as asmonite_cc did
    mark_line(toks[token - 1].line);
    epilogue();
    if (local_slots > most) fail(line, "cbelle: more locals than its frame has room for (an error of cbelle)");
    patch_frame(local_slots);
    if (xtensa()) xtensa_function_end(s, start);
    if (wasm()) wasm_function_end(s, start);
    // the map: the function, its parameters and locals, the first instruction of each of its lines; "in 2" before the
    // records of a function of another file than the one before; the lines without the number of the file
    if ((line >> LINE_BITS) != map_file) {
        map_file = line >> LINE_BITS;
        map_str("in ");
        map_int(map_file);
        map_newline();
    }
    map_str("func ");
    map_token(syms[s].name);
    map_str(" ");
    map_code(syms[s].offset);
    map_str(" ");
    map_code(code_length);
    map_str(" ");
    map_int(line & LINE_MASK);
    map_newline();
    for (int i = 0; i < local_count; i++) {
        if (local_already_in_map(i) || locals[i].global >= 0) continue;    // a static variable: a global of the map
        if (toks[locals[i].name].kind != TK_NAME) continue;                // the block of a struct as a value
        if (locals[i].offset > 0) map_str("param ");
        else map_str("local ");
        map_token(syms[s].name);
        map_str(" ");
        map_token(locals[i].name);
        map_str(" ");
        map_int(local_place(i));
        map_str(" ");
        int t = locals[i].type;
        if (locals[i].count > 0) {
            // an array (also of structs): its element and its sizes
            map_array(t);
            map_sizes(locals[i].count, locals[i].dims, locals[i].ndims);
        } else map_type(t);
        map_newline();
    }
    for (int i = 0; i < map_count; i++) {
        map_str("line ");
        map_code(map_entries[i].offset);
        map_str(" ");
        map_int(map_entries[i].line & LINE_MASK);
        map_newline();
    }
}

int find_main() {
    for (int i = 0; i < sym_total; i++) {
        if (tok_is(syms[i].name, "main")) return i;
    }
    return -1;
}

// The functions main reaches (plan_sprache.md F1): a function that no reached function names (calls it, takes &f or
// passes it) has no code in the program. reached: per symbol 1 when main reaches it; the names of the functions with
// a body in a small hash table (fn_bucket: a symbol + 1 per bucket, fn_next: the next one in its bucket).
enum { FN_BUCKETS = 1024 };
int *reached = 0;
int *fn_bucket = 0;
int *fn_next = 0;

int name_hash(int k) {
    char *p = tok_text(k);
    unsigned h = (unsigned)toks[k].length;
    for (int i = 0; i < toks[k].length; i++) h = h * 31 + (unsigned)(p[i] & 255);
    return (int)(h & (FN_BUCKETS - 1));
}

// the function with a body that token k names, or -1
int function_named(int k) {
    for (int s = fn_bucket[name_hash(k)] - 1; s >= 0; s = fn_next[s] - 1) {
        if (toks_same(syms[s].name, k)) return s;
    }
    return -1;
}

// from main on: each reached function's tokens (from its head to the "}" of its body) are looked through for the
// names of functions; a name counts wherever it stands (a call, &f, an argument), so nothing used is left out
void mark_reached(int m) {
    int n = sym_total;
    reached = (int *)grow_bytes(0, 4 * n + 4);
    fn_next = (int *)grow_bytes(0, 4 * n + 4);
    fn_bucket = (int *)grow_bytes(0, 4 * FN_BUCKETS);
    int *work = (int *)grow_bytes(0, 4 * n + 4);
    for (int s = 0; s < n; s++) {
        if (syms[s].kind == SK_FUNC && syms[s].body >= 0) {
            int h = name_hash(syms[s].name);
            fn_next[s] = fn_bucket[h];
            fn_bucket[h] = s + 1;
        }
    }
    int top = 0;
    if (m >= 0) {
        reached[m] = 1;
        work[top++] = m;
    }
    // a DLL: from its exported functions on (m is -1)
    for (int s = 0; s < n; s++) {
        if (syms[s].exported && !reached[s]) {
            reached[s] = 1;
            work[top++] = s;
        }
    }
    // a function as the value of a pointer of the top level (op ops[] = {add, sub}): main puts it in
    for (int i = 0; i < pointer_value_count; i++) {
        int k = pointer_values[i].string;
        if (toks[k].kind != TK_NAME) continue;
        int f = function_named(k);
        if (f >= 0 && !reached[f]) {
            reached[f] = 1;
            work[top++] = f;
        }
    }
    if (m >= 0 && main_has_args(m)) {
        // main(int argc, char **argv): its start calls con_main_args
        int c = function_of("con_main_args");
        reached[c] = 1;
        work[top++] = c;
    }
    while (top > 0) {
        int k = syms[work[--top]].body, depth = 0;
        while (!(toks[k].kind == TK_OP && tok_is(k, "{"))) k++;
        while (1) {
            if (toks[k].kind == TK_OP && tok_is(k, "{")) depth++;
            else if (toks[k].kind == TK_OP && tok_is(k, "}")) {
                depth--;
                if (depth == 0) break;
            } else if (toks[k].kind == TK_NAME) {
                int f = function_named(k);
                if (f >= 0 && !reached[f]) {
                    reached[f] = 1;
                    work[top++] = f;
                }
            }
            k++;
        }
    }
}

// a function main does not reach: translated and checked as any other (an error in it is an error, as in C), then
// its code, fixups, strings and map records taken back (WebAssembly: its entry in the functions too)
void compile_unreached() {
    int code = code_length, fixes = fixup_count, strings = string_count, map = map_length, file = map_file;
    int funcs = wasm_func_count;
    compile_function();
    code_length = code;
    fixup_count = fixes;
    string_count = strings;
    map_length = map;
    map_file = file;
    wasm_func_count = funcs;
    compare_end = -1;
}

// a DLL: without main, with at least one exported function (main checks the target)
void dll_checks(int m) {
    int line = dll_line;
    if (line == 0) line = 1;
    if (m >= 0) fail(toks[syms[m].name].line, "a DLL has no main: other programs call its functions (#pragma export)");
    int n = 0;
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].exported) n++;
    }
    if (n == 0) fail(line, "a DLL with nothing to call: #pragma export above an int __stdcall function");
}

// The entry of a DLL (DllMain, in front of the functions): Windows calls it with (module, reason, reserved),
// stdcall. At reason 1 (DLL_PROCESS_ATTACH) the addresses of the pointers of the top level go in, as at the start of
// main; the value 1: the DLL loads. x64: the three in rcx, edx, r8, ARM64 in x0, w1, x2; a module at 2 GB or above
// (its address in rcx, x0) says 0 there, the DLL does not load (the pointers of cBelle have 32 bits, widened with
// their sign).
void emit_dll_start() {
    if (windows_arm()) {
        // Thumb (32 bits: any place will do): the three in r0, r1, r2; the jump is a b.w (as in a function); the
        // division behind it
        int over = new_label();
        thumb(0xB580);                              // push {r7, lr}
        thumb(0x2901);                              // cmp r1, #1
        thumb(0xD000 + b_over());                   // beq over the b.w
        thumb_b(over);
        emit_pointer_values();
        emit_label(over);
        thumb(0x2001);                              // movs r0, #1
        thumb(0xBD80);                              // pop {r7, pc}
        thumb_division();
        return;
    }
    if (arm64()) {
        a64(0xA9BF7BFD);                            // stp x29, x30, [sp, #-16]!
        a64(0x910003FD);                            // mov x29, sp
        a64(0x7100043F);                            // cmp w1, #1
        int over = code_length;
        a64(0x54000001);                            // b.ne over
        a64(0xD35FFC09);                            // lsr x9, x0, #31
        int refuse = code_length;
        a64(0xB5000009);                            // cbnz x9, refuse
        emit_pointer_values();
        patch_word(over, 0x54000001 | ((unsigned)(((code_length - over) / 4) & 0x7FFFF) << 5));
        a64(0x52800020);                            // over: mov w0, #1
        a64(0x14000002);                            // b done
        patch_word(refuse, 0xB5000009 | ((unsigned)(((code_length - refuse) / 4) & 0x7FFFF) << 5));
        a64(0x52800000);                            // refuse: mov w0, #0
        a64(0xA8C17BFD);                            // done: ldp x29, x30, [sp], #16
        a64(0xD65F03C0);                            // ret
        return;
    }
    if (x64()) {
        // push rbp; mov rbp, rsp; push rbx; sub rsp, 8; cmp edx, 1; jne over
        emit_hex_bytes("55 48 8B EC 53 48 83 EC 08 83 FA 01 0F 85");
        int over = code_length;
        emit_hex_bytes("00 00 00 00");
        emit_hex_bytes("48 8B C1 48 C1 E8 1F 0F 85");   // mov rax, rcx; shr rax, 31; jnz refuse
        int refuse = code_length;
        emit_hex_bytes("00 00 00 00");
        emit_pointer_values();
        patch_word(over, (unsigned)(code_length - over - 4));
        emit_hex_bytes("B8 01 00 00 00 EB 02");         // over: mov eax, 1; jmp done
        patch_word(refuse, (unsigned)(code_length - refuse - 4));
        emit_hex_bytes("33 C0 48 83 C4 08 5B 5D C3");   // refuse: xor eax, eax; done: add rsp, 8; pop rbx; pop rbp; ret
        return;
    }
    emit_hex_bytes("55 8B EC 83 7D 0C 01 0F 85");   // push ebp; mov ebp, esp; cmp dword [ebp + 12], 1; jne over
    int over = code_length;
    emit_hex_bytes("00 00 00 00");
    emit_pointer_values();
    patch_word(over, (unsigned)(code_length - over - 4));
    emit_hex_bytes("B8 01 00 00 00 5D C2 0C 00");   // over: mov eax, 1; pop ebp; ret 12
}

void second_pass() {
    map_str("asmonite-map 1\r\nsource ");
    map_str(source_name);
    map_newline();
    // the files the program includes: "file 1 name"
    for (int f = 1; f < file_count; f++) {
        map_str("file ");
        map_int(f);
        map_str(" ");
        map_str(file_text + files[f].name);
        map_newline();
    }
    // int main(): its value is the exit code; void main(): the exit code 0. A DLL: no main, its entry instead
    int m = find_main();
    if (make_dll) {
        dll_checks(m);
        emit_dll_start();
        mark_reached(-1);
    } else {
        if (m < 0 || syms[m].kind != SK_FUNC || is_pointer(syms[m].type) || syms[m].type == TY_U32 ||
            wide_type(syms[m].type) || (syms[m].param_count != 0 && !main_has_args(m)))
            fail(1, "the program needs int main(), int main(int argc, char **argv) or void main() (the value is the "
                    "exit code, else 0)");
        if (main_has_args(m) && function_of("con_main_args") < 0)
            fail(toks[syms[m].name].line, "main(int argc, char **argv) takes its arguments from the library: "
                                          "#include \"console.c\"");
        emit_program_start(m, syms[m].type == TY_NONE);
        mark_reached(m);
    }
    token = 0;
    while (toks[token].kind != TK_EOF) {
        // a function with its body starts here, else a declaration: the first pass has read it
        int s = -1;
        for (int i = 0; i < sym_total; i++) {
            if (syms[i].body == token) s = i;
        }
        if (s >= 0 && reached[s]) compile_function();
        else if (s >= 0) compile_unreached();
        else if (toks[token].kind == TK_PRAGMA || toks[token].kind == TK_AT || toks[token].kind == TK_EXPORT) token++;
        else {
            while (!is_op(";")) token++;
            token++;
        }
    }
}

// ========== OUTPUT: the file of each format ==========

// ---------- the file: what every format shares (the imports, the bytes of the image, the data, the code) ----------
// The image is the bytes of the file; put_* write into it.

// the functions of the DLLs, ordered by their DLL
struct import {
    int name;           // the token of the name (-1: ExitProcess or exit, -2: mallopt; not in the source)
    int dll;            // the number of the DLL
    int hint;           // the place of the hint and name of the function in .idata
    int address;        // the address of its slot in the address table; call [slot] goes through it
};
struct import *imports = 0;
int import_count = 0;
// the DLLs: the token of the #pragma import that names it; the first one is kernel32.dll (-1), for ExitProcess
struct dll {
    int token;
    int name_place;     // the place of its name in .idata
};
struct dll *dlls = 0;
int dll_count = 0;
char *image = 0;
int image_length = 0;

void add_import(int k, int d) {
    imports = (struct import *)ensure_room((char *)imports, import_count, sizeof(struct import));
    imports[import_count].name = k;
    imports[import_count].dll = d;
    import_count++;
}

// the number of the DLL of #pragma import token k (-1: kernel32.dll); a new one goes behind the others
int dll_number(int k) {
    for (int d = 0; d < dll_count; d++) {
        if (same_dll(dlls[d].token, k)) return d;
    }
    dlls = (struct dll *)ensure_room((char *)dlls, dll_count, sizeof(struct dll));
    dlls[dll_count].token = k;
    dll_count++;
    return dll_count - 1;
}

int dll_name_length(int d) {
    if (dlls[d].token >= 0) return toks[dlls[d].token].length;
    return str_len(default_dll());
}

// the first import of DLL d (each DLL has one at least)
int first_import(int d) {
    for (int i = 0; i < import_count; i++) {
        if (imports[i].dll == d) return i;
    }
    return -1;
}

// the import that is the function of hidden name h (-1: ExitProcess, exit; -2: mallopt), or -1
int hidden_import(int h) {
    for (int i = 0; i < import_count; i++) {
        if (imports[i].name == h || (imports[i].name >= 0 && tok_is(imports[i].name, hidden_name(h)))) return i;
    }
    return -1;
}

int exit_import() {
    return hidden_import(-1);
}

// the import of the function of symbol s
int import_of(int s) {
    for (int i = 0; i < import_count; i++) {
        if (imports[i].name == syms[s].name) return i;
    }
    return -1;
}

int import_name_length(int i) {
    if (imports[i].name >= 0) return toks[imports[i].name].length;
    return str_len(hidden_name(imports[i].name));
}

int align(int v, int a) {
    return (v + a - 1) / a * a;
}

int max1(int v) {
    if (v < 1) return 1;
    return v;
}

// the 3 bytes of an instruction of Xtensa at off
void put24(int off, int v) {
    image[off] = v & 255;
    image[off + 1] = (v >> 8) & 255;
    image[off + 2] = (v >> 16) & 255;
}

void put16(int off, int v) {
    image[off] = v & 255;
    image[off + 1] = (v >> 8) & 255;
}

void put32(int off, unsigned v) {
    for (int i = 0; i < 4; i++) {
        image[off + i] = (int)(v & 255);
        v >>= 8;
    }
}

// the bytes of hex text s at off
void put_hex(int off, const char *s) {
    int i = 0;
    while (s[i] != 0) {
        if (s[i] == ' ') i++;
        else {
            image[off] = hex_pair(s + i);
            off++;
            i += 2;
        }
    }
}

// text s with a 0 at off
void put_str(int off, const char *s) {
    str_copy(image + off, s);
}

// the text of token k with a 0 at off
void put_text(int off, int k) {
    for (int i = 0; i < toks[k].length; i++) image[off + i] = pool[toks[k].start + i];
}

// The data of an exe of Windows or an ELF of Linux: the places of the globals, the strings and the arrays in it, its
// size (data_size) and the size of its part in the file (data_file):
//          4 zero bytes | globals | string literals | arrays with values |
//          -- the file ends here, the rest is memory only (all 0) --
//          arrays of int | arrays of char
int data_size = 0, data_file = 0;

// symbol i is an array without values: behind the data of the file, 0 at the start
int zero_array(int i) {
    return syms[i].kind == SK_ARRAY && syms[i].high == 0;
}

// the bytes of array i without values (not of char) in the data: size each element, a short array and structs
// rounded up to whole words
int zero_array_bytes(int i, int size) {
    if (short_pointer(syms[i].type)) return (2 * syms[i].count + 3) / 4 * 4;
    if (has_struct(syms[i].type)) return (sdefs[struct_of(syms[i].type)].size * syms[i].count + 3) / 4 * 4;
    return size * syms[i].count;
}

// the arrays with values (int t[] = {1, 2, 3}) from dsize on, in the data of the file, each on a multiple of 4 (of 8
// with elements of 8 bytes); the size behind them (dsize itself without such arrays)
int place_valued_arrays(int dsize) {
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_ARRAY && syms[i].high > 0) {
            dsize = align(dsize, 4);
            if (syms[i].type == TY_PI64 || syms[i].type == TY_PU64) dsize = align(dsize, 8);
            syms[i].offset = dsize;
            dsize += syms[i].high;
        }
    }
    return dsize;
}

// their bytes into the data at dptr of the image
void put_valued_arrays(int dptr) {
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_ARRAY && syms[i].high > 0) {
            for (int j = 0; j < syms[i].high; j++) image[dptr + syms[i].offset + j] = array_bytes[syms[i].value + j];
        }
    }
}

void data_layout() {
    int dsize = 4;
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_GLOBAL && wide_type(syms[i].type)) {
            // a long long: 8 bytes on a multiple of 8
            dsize = align(dsize, 8);
            syms[i].offset = dsize;
            dsize += 8;
        } else if (syms[i].kind == SK_GLOBAL) {
            syms[i].offset = dsize;
            dsize += 4;
        }
    }
    for (int i = 0; i < string_count; i++) {
        strs[i].offset = dsize;
        dsize += toks[strs[i].token].length + 1;
    }
    dsize = align(place_valued_arrays(align(dsize, 4)), 4);
    data_file = dsize;
    for (int i = 0; i < sym_total; i++) {
        int t = syms[i].type;
        if (zero_array(i) && t != TY_PCHAR) {
            // an array of long long, a struct with one: on a multiple of 8, 8 bytes each element
            int size = 4;
            if (t == TY_PI64 || t == TY_PU64) size = 8;
            if (size == 8 || (has_struct(t) && eight_byte_struct(struct_of(t))))
                dsize = align(dsize, 8);
            syms[i].offset = dsize;
            dsize += zero_array_bytes(i, size);
        }
    }
    for (int i = 0; i < sym_total; i++) {
        if (zero_array(i) && syms[i].type == TY_PCHAR) {
            syms[i].offset = dsize;
            dsize += syms[i].count;
        }
    }
    data_size = dsize;
}

// the values of the globals and the strings into the data at dptr of the image, the code at cptr
void put_program(int cptr, int dptr) {
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_GLOBAL) put32(dptr + syms[i].offset, (unsigned)syms[i].value);
        if (syms[i].kind == SK_GLOBAL && wide_type(syms[i].type))
            put32(dptr + syms[i].offset + 4, (unsigned)syms[i].high);
    }
    for (int i = 0; i < string_count; i++) put_text(dptr + strs[i].offset, strs[i].token);
    put_valued_arrays(dptr);
    for (int i = 0; i < code_length; i++) image[cptr + i] = program_code[i];
}

// The addresses into the code of x86 and x64 at cptr of the image (the data at drva). FX_LABEL/FX_FUNC are relative to
// the end of the 4-byte field (x86 rel32); all others are absolute addresses, on x64 relative too (the field is the
// end of its instruction: [rip + d]).
void x86_fixups(int cptr, int drva) {
    for (int i = 0; i < fixup_count; i++) {
        int p = fixups[i].offset, k = fixups[i].kind, v = fixups[i].target, a = 0;
        switch (k) {
        case FX_LABEL: a = label_offset[v] - p - 4; break;
        case FX_FUNC: a = syms[v].offset - p - 4; break;
        case FX_FADDR: a = pe_base() + CODE_RVA + syms[v].offset; break;
        case FX_SYM: a = pe_base() + drva + syms[v].offset; break;
        case FX_STR: a = pe_base() + drva + strs[v].offset; break;
        case FX_STACK: a = IMAGE_BASE + stack_rva + STACK_SIZE; break;
        case FX_EXT: a = imports[import_of(v)].address; break;
        default: a = imports[hidden_import(-1 - v)].address;      // FX_EXIT: exit (v 0), mallopt (v 1)
        }
        if (x64() && k != FX_LABEL && k != FX_FUNC) {
            if (k == FX_SYM || k == FX_STR || k == FX_STACK) a -= pe_base();
            a -= CODE_RVA + p + 4;
        }
        put32(cptr + p, (unsigned)a);
    }
}

// bl at off to off + 4 + d (+-4 MB: the bits J1 and J2 of the second halfword 1)
void put_bl(int off, int d) {
    put16(off, 0xF000 | ((d >> 12) & 0x7FF));
    put16(off + 2, 0xF800 | ((d >> 1) & 0x7FF));
}

// ---------- the file: PE (Windows on x86, x64, ARM64 and ARM32) ----------
// The headers (0x200 bytes), .text from 0x1000, .data, .idata, each at a multiple of 0x1000 in memory and of
// 0x200 in the file.

// a header of a section at off: its name, size, address, size and place in the file, flags
void section(int off, const char *name, int vsize, int rva, int rawsize, int rawptr, unsigned flags) {
    put_str(off, name);
    put32(off + 8, (unsigned)vsize);
    put32(off + 12, (unsigned)rva);
    put32(off + 16, (unsigned)rawsize);
    put32(off + 20, (unsigned)rawptr);
    put32(off + 36, flags);
}

// the headers of an exe for x86 (PE32): the PE header at 0x80, the sections behind it
void x86_headers(int craw, int draw, int iraw, int dsize, int dfile, int drva, int irva, int isize, int nd, int csize,
                 int dptr, int iptr) {
    put_hex(0x80, "50 45 00 00 4C 01 03 00");       // PE, i386, 3 sections
    // the size of the optional header; executable, 32 bit, no relocations; PE32
    put_hex(0x94, "E0 00 0F 01 0B 01");
    put32(0x9C, (unsigned)craw);                    // size of code
    put32(0xA0, (unsigned)(draw + iraw));           // size of initialized data
    put32(0xA4, (unsigned)(dsize - dfile));         // size of uninitialized data
    put32(0xA8, CODE_RVA);                          // entry point
    put32(0xAC, CODE_RVA);                          // base of code
    put32(0xB0, (unsigned)drva);                    // base of data
    put32(0xB4, (unsigned)pe_base());
    put32(0xB8, SECTION_ALIGN);
    put32(0xBC, FILE_ALIGN);
    put16(0xC0, 4);                                 // operating system version
    put16(0xC8, 4);                                 // subsystem version
    put32(0xD0, (unsigned)align(irva + max1(isize), SECTION_ALIGN));    // size of image
    put32(0xD4, FILE_ALIGN);                        // size of headers
    put16(0xDC, 3 - gui);                           // subsystem: console, or windows (2)
    put32(0xE0, 0x100000);                          // stack reserve, commit, heap reserve, commit
    put32(0xE4, 0x1000);
    put32(0xE8, 0x100000);
    put32(0xEC, 0x1000);
    put32(0xF4, 16);                                // number of data directories
    put32(0x100, (unsigned)irva);                   // the import table
    put32(0x104, (unsigned)(20 * (nd + 1)));
    section(0x178, ".text", csize, CODE_RVA, craw, FILE_ALIGN, 0x60000020);
    section(0x1A0, ".data", dsize, drva, draw, dptr, 0xC0000040);
    section(0x1C8, ".idata", isize, irva, iraw, iptr, 0xC0000040);
}

// the headers of an exe for Windows on ARM64 (PE32+): the PE header at 0x80, the sections behind it (at 0x188). It
// does not say "large address aware", so Windows gives it its memory below 2 GB (the pointers have 32 bits); it can
// be put anywhere (dynamic base: Windows on ARM64 wants it), the code reaches everything from the pc. x64: the same
// headers with another machine (layout puts it in), its code reaches everything from rip.
void a64_headers(int craw, int idata, int uninit, int irva, int isize, int nd) {
    put_hex(0x80, "50 45 00 00 64 AA 03 00");       // PE, ARM64, 3 sections
    // the size of the optional header; executable; PE32+
    put_hex(0x94, "F0 00 02 00 0B 02");
    put32(0x9C, (unsigned)craw);                    // size of code
    put32(0xA0, (unsigned)idata);                   // size of initialized data
    put32(0xA4, (unsigned)uninit);                  // size of uninitialized data
    put32(0xA8, CODE_RVA);                          // entry point
    put32(0xAC, CODE_RVA);                          // base of code
    put32(0xB0, 0x40000000);                        // image base 0x140000000 (8 bytes)
    put32(0xB4, 1);
    put32(0xB8, SECTION_ALIGN);
    put32(0xBC, FILE_ALIGN);
    put16(0xC0, 6);                                 // operating system version
    put16(0xC8, 6);                                 // subsystem version
    put32(0xD0, (unsigned)align(irva + max1(isize), SECTION_ALIGN));    // size of image
    put32(0xD4, FILE_ALIGN);                        // size of headers
    put16(0xDC, 3 - gui);                           // subsystem: console, or windows (2)
    put16(0xDE, 0x140);                             // dynamic base, NX compatible
    put32(0xE0, 0x100000);                          // stack reserve, commit, heap reserve, commit (8 bytes each)
    put32(0xE8, 0x1000);
    put32(0xF0, 0x100000);
    put32(0xF8, 0x1000);
    put32(0x104, 16);                               // number of data directories
    put32(0x110, (unsigned)irva);                   // the import table
    put32(0x114, (unsigned)(20 * (nd + 1)));
}

// the instruction at off of the image
unsigned a64_word_at(int off) {
    unsigned w = 0;
    for (int i = 3; i >= 0; i--) w = (w << 8) | (unsigned)(image[off + i] & 255);
    return w;
}

// The addresses into the code of ARM64, each from the place of its instruction (all from the pc): b and bl (26 bits
// of words), cbz, cbnz and b.cond (19 bits); adrp (the page, 4 KB) and the add or ldr/str behind it (the rest of 12
// bits, in units of its size for ldr/str).
void a64_fixups(int cptr, int drva) {
    for (int i = 0; i < fixup_count; i++) {
        int p = fixups[i].offset;
        int k = fixups[i].kind;
        int v = fixups[i].target;
        int here = CODE_RVA + p;
        int t = 0;
        switch (k) {
        case FX_LABEL: t = CODE_RVA + label_offset[v]; break;
        case FX_FUNC: t = CODE_RVA + syms[v].offset; break;
        case FX_FADDR: t = CODE_RVA + syms[v].offset; break;
        case FX_SYM: t = drva + syms[v].offset; break;
        case FX_STR: t = drva + strs[v].offset; break;
        case FX_EXT: t = imports[import_of(v)].address; break;
        case FX_BASE: t = 0; break;
        case FX_STACK: t = stack_rva + STACK_SIZE; break;
        default: t = imports[hidden_import(-1 - v)].address;      // FX_EXIT: exit (v 0), mallopt (v 1)
        }
        int at = cptr + p;
        unsigned w = a64_word_at(at);
        if (k == FX_LABEL || k == FX_FUNC) {
            unsigned d = (unsigned)((t - here) / 4);
            if ((w & 0x7C000000) == 0x14000000) w = w | (d & 0x3FFFFFF);
            else w = w | ((d & 0x7FFFF) << 5);
            put32(at, w);
        } else {
            unsigned page = (unsigned)((t >> 12) - (here >> 12));
            put32(at, w | ((page & 3) << 29) | (((page >> 2) & 0x7FFFF) << 5));
            unsigned w2 = a64_word_at(at + 4), lo = (unsigned)(t & 0xFFF);
            if ((w2 & 0x3B000000) == 0x39000000) lo = lo >> (w2 >> 30);     // ldr/str: in units of its size
            put32(at + 4, w2 | (lo << 10));
        }
    }
}

void elf_arm_fixups(int cptr, int drva);

// Windows on ARM and a DLL of x86: the base relocations of the words of the code that hold an address of the image (the
// loader moves them with the image): a block for each page of 4 KB, its RVA and its size, then an entry of 2 bytes for each word
// (IMAGE_REL_BASED_HIGHLOW: 3 << 12 | its place in the page), a 0 that makes the size a multiple of 4. At at of the
// image (fill 0: only counted); the size in bytes.
int arm_relocs(int at, int fill) {
    int size = 0, i = 0;
    while (i < fixup_count) {
        int k = fixups[i].kind;
        if (k != FX_SYM && k != FX_STR && k != FX_EXT && k != FX_EXIT && k != FX_FADDR) {
            i++;
            continue;
        }
        int page = (CODE_RVA + fixups[i].offset) & ~0xFFF, head = size, n = 0;
        size += 8;
        while (i < fixup_count) {
            int kind = fixups[i].kind, rva = CODE_RVA + fixups[i].offset;
            if (kind == FX_SYM || kind == FX_STR || kind == FX_EXT || kind == FX_EXIT || kind == FX_FADDR) {
                if ((rva & ~0xFFF) != page) break;
                if (fill) put16(at + size, 0x3000 | (rva & 0xFFF));
                size += 2;
                n++;
            }
            i++;
        }
        if (n % 2 == 1) size += 2;
        if (fill) {
            put32(at + head, (unsigned)page);
            put32(at + head + 4, (unsigned)(size - head));
        }
    }
    return size;
}

// ---------- a DLL (the four Windows targets): its export table ----------

// the name at token a before the one at token b, by their bytes (the order of the names of an export table)
int tok_before(int a, int b) {
    char *p = tok_text(a);
    char *q = tok_text(b);
    int n = toks[a].length, m = toks[b].length;
    for (int i = 0; i < n && i < m; i++) {
        int x = p[i] & 255, y = q[i] & 255;
        if (x != y) return x < y;
    }
    return n < m;
}

// the exported functions, sorted by their names (Windows looks a name up by halving the list)
int *export_list = 0;
int export_count = 0;

void sort_exports() {
    export_list = (int *)grow_bytes(0, 4 * sym_total + 4);
    export_count = 0;
    for (int s = 0; s < sym_total; s++) {
        if (!syms[s].exported) continue;
        int j = export_count;
        while (j > 0 && tok_before(syms[s].name, syms[export_list[j - 1]].name)) {
            export_list[j] = export_list[j - 1];
            j--;
        }
        export_list[j] = s;
        export_count++;
    }
}

// the name of the DLL in its export table: the name of the file without its folder (its index in output_name)
int dll_name_start() {
    int start = 0;
    for (int i = 0; output_name[i] != 0; i++) {
        if (output_name[i] == '\\' || output_name[i] == '/' || output_name[i] == ':') start = i + 1;
    }
    return start;
}

// The export table at at of the image, rva its place in memory (fill 0: only counted); its size: the directory (40
// bytes), the addresses of the functions, the places of their names, their numbers (2 bytes each: number i is
// address i, the first one 1), the name of the DLL, the names of the functions
int export_table(int at, int rva, int fill) {
    int n = export_count;
    int eat = 40, names = eat + 4 * n, ords = names + 4 * n, dname = ords + 2 * n;
    int size = dname + str_len(output_name + dll_name_start()) + 1;
    for (int i = 0; i < n; i++) {
        int k = syms[export_list[i]].name;
        if (fill) {
            put32(at + eat + 4 * i, (unsigned)(CODE_RVA + syms[export_list[i]].offset + windows_arm()));
            put32(at + names + 4 * i, (unsigned)(rva + size));
            put16(at + ords + 2 * i, i);
            put_text(at + size, k);
        }
        size += toks[k].length + 1;
    }
    if (fill) {
        put32(at + 12, (unsigned)(rva + dname));
        put32(at + 16, 1);
        put32(at + 20, (unsigned)n);
        put32(at + 24, (unsigned)n);
        put32(at + 28, (unsigned)(rva + eat));
        put32(at + 32, (unsigned)(rva + names));
        put32(at + 36, (unsigned)(rva + ords));
        put_str(at + dname, output_name + dll_name_start());
    }
    return size;
}

// the headers of a DLL of x86 and ARM32 (after arm_headers): "DLL" in the characteristics and without "no
// relocations": Windows puts it anywhere (dynamic base, NX); the export table at exp of .idata (esize bytes), the
// base relocations at rel (rsize bytes, arm_relocs); the entry is DllMain (emit_dll_start). x64 and ARM64 (PE32+):
// the code needs no relocations, it reaches everything from rip or pc. x64: base 0x10000000, NX without dynamic base
// (Windows keeps it there if it can). ARM64: Windows loads an ARM64 image only with dynamic base and a base from
// 4 GB (tried on Windows 10 on ARM: below that LoadLibrary says "bad format"), so base 0x180000000 with dynamic base,
// as the headers of the exe have; Windows puts it low then, without "large address aware" (DllMain checks 2 GB)
void dll_headers(int irva, int exp, int esize, int rel, int rsize) {
    if (x64() || arm64()) {
        put16(0x96, 0x2002);                        // executable, DLL
        if (arm64()) {
            put32(0xB0, 0x80000000);                // image base 0x180000000 (8 bytes); dynamic base, NX stay
            put32(0xB4, 1);
        } else {
            put32(0xB0, DLL_BASE);                  // image base (8 bytes)
            put32(0xB4, 0);
            put16(0xDE, 0x100);                     // NX compatible
        }
        put32(0x108, (unsigned)(irva + exp));       // the export table
        put32(0x10C, (unsigned)esize);
        return;
    }
    put16(0x96, 0x2102);                            // executable, 32 bit, DLL
    put16(0xDE, 0x140);
    put32(0xF8, (unsigned)(irva + exp));            // the export table
    put32(0xFC, (unsigned)esize);
    put32(0x120, (unsigned)(irva + rel));           // the base relocations
    put32(0x124, (unsigned)rsize);
}

// the headers of an exe for Windows on ARM with 32 bits (PE32, ARMNT): those of x86 with the machine 0x01C4, without
// "no relocations" (Windows on ARM puts it anywhere: dynamic base, NX; the base relocations at rel of .idata, rsize
// bytes), the entry point with the bit of Thumb, version 6 of the system
void arm_headers(int irva, int rel, int rsize) {
    put16(0x84, 0x01C4);
    put16(0x96, 0x0102);                            // executable, 32 bit
    put32(0xA8, CODE_RVA + 1);
    put16(0xC0, 6);
    put16(0xC8, 6);
    put16(0xDE, 0x140);
    put32(0x120, (unsigned)(irva + rel));           // the base relocations
    put32(0x124, (unsigned)rsize);
}

// The layout of an exe of Windows, then the fixups.
// .data:   the data (data_layout)
// .idata:  the import descriptor of kernel32.dll (20 bytes), then one of zeros |
//          the lookup table (4 bytes for each function, then 0) | the address table (the same) |
//          the name of the DLL, then the hint and name of each of its functions, each at an even place
void layout() {
    data_layout();
    int dsize = data_size, dfile = data_file;
    // .idata: a descriptor for each DLL and one of zeros, the lookup table, the address table (in both the slots of
    // each DLL, then a 0), the names (each at an even place). Import i has slot i + its DLL (the 0s before it).
    // A slot has 4 bytes, on ARM64 and x64 (PE32+) 8.
    int nd = dll_count, ni = import_count, ws = 4;
    if (arm64() || x64()) ws = 8;
    int ilt = align(20 * (nd + 1), ws), iat = ilt + ws * (ni + nd), isize = iat + ws * (ni + nd);
    for (int d = 0; d < nd; d++) {
        dlls[d].name_place = isize;
        isize = align(isize + dll_name_length(d) + 1, 2);
    }
    for (int i = 0; i < ni; i++) {
        imports[i].hint = isize;
        isize = align(isize + 2 + import_name_length(i) + 1, 2);
    }
    // a DLL: its export table behind the names
    int exp = 0, esize = 0;
    if (make_dll) {
        sort_exports();
        exp = align(isize, 4);
        esize = export_table(0, 0, 0);
        isize = exp + esize;
    }
    // Windows on ARM and a DLL of x86: the base relocations behind them
    int rel = 0, rsize = 0;
    if (windows_arm() || (make_dll && !x64() && !arm64())) {
        rel = align(isize, 4);
        rsize = arm_relocs(0, 0);
        isize = rel + rsize;
    }
    // the sections
    int csize = code_length;
    int craw = align(csize, FILE_ALIGN);
    int drva = CODE_RVA + align(max1(csize), SECTION_ALIGN);
    int dptr = FILE_ALIGN + craw;
    int draw = align(dfile, FILE_ALIGN);
    int irva = drva + align(max1(dsize), SECTION_ALIGN);
    int iptr = dptr + draw;
    int iraw = align(isize, FILE_ALIGN);
    data_rva = drva;
    image_length = iptr + iraw;
    image = grow_bytes(0, image_length);
    // the DOS header and its stub; the PE header at 0x80
    put_hex(0, "4D 5A 80 00 01 00 00 00 04 00 10 00 FF FF 00 00 40 01 00 00 00 00 00 00 40 00 00 00 00 00 00 00");
    put_hex(0x3C, "80 00 00 00 0E 1F BA 0E 00 B4 09 CD 21 B8 01 4C CD 21");
    put_str(0x4E, "This program cannot be run in DOS mode.\r\n$");
    if (arm64() || x64()) {
        a64_headers(craw, draw + iraw, dsize - dfile, irva, isize, nd);
        if (x64()) put16(0x84, 0x8664);             // the machine: x64
        section(0x188, ".text", csize, CODE_RVA, craw, FILE_ALIGN, 0x60000020);
        section(0x1B0, ".data", dsize, drva, draw, dptr, 0xC0000040);
        section(0x1D8, ".idata", isize, irva, iraw, iptr, 0xC0000040);
    } else x86_headers(craw, draw, iraw, dsize, dfile, drva, irva, isize, nd, csize, dptr, iptr);
    if (windows_arm()) arm_headers(irva, rel, rsize);
    if (make_dll) dll_headers(irva, exp, esize, rel, rsize);
    // .idata
    for (int d = 0; d < nd; d++) {
        int first = ws * (first_import(d) + d);
        put32(iptr + 20 * d, (unsigned)(irva + ilt + first));
        put32(iptr + 20 * d + 12, (unsigned)(irva + dlls[d].name_place));
        put32(iptr + 20 * d + 16, (unsigned)(irva + iat + first));
        if (dlls[d].token >= 0) put_text(iptr + dlls[d].name_place, dlls[d].token);
        else put_str(iptr + dlls[d].name_place, default_dll());
    }
    for (int i = 0; i < ni; i++) {
        int slot = ws * (i + imports[i].dll);
        put32(iptr + ilt + slot, (unsigned)(irva + imports[i].hint));
        put32(iptr + iat + slot, (unsigned)(irva + imports[i].hint));
        // ARM64 and x64: the place of the slot (the code reaches it from the pc, from rip)
        if (arm64() || x64()) imports[i].address = irva + iat + slot;
        else imports[i].address = pe_base() + irva + iat + slot;
        if (imports[i].name >= 0) put_text(iptr + imports[i].hint + 2, imports[i].name);
        else put_str(iptr + imports[i].hint + 2, hidden_name(imports[i].name));
    }
    // .data and .text, then the addresses into the code
    put_program(FILE_ALIGN, dptr);
    if (arm64()) a64_fixups(FILE_ALIGN, drva);
    else if (windows_arm()) {
        elf_arm_fixups(FILE_ALIGN, drva);
        arm_relocs(iptr + rel, 1);
    } else x86_fixups(FILE_ALIGN, drva);
    if (make_dll) {
        export_table(iptr + exp, irva + exp, 1);
        if (target == TARGET_WINDOWS) arm_relocs(iptr + rel, 1);    // Windows on ARM: above
    }
}

// ---------- the file: ELF (Linux) ----------

// The addresses into the Thumb code of Linux and Windows on ARM at cptr of the image (the data at drva): b (from the
// instruction + 4, +-2 KB), bl, the words of the addresses (of the data, the strings, the slots of the imports)
void elf_arm_fixups(int cptr, int drva) {
    for (int i = 0; i < fixup_count; i++) {
        int p = fixups[i].offset, k = fixups[i].kind, v = fixups[i].target;
        switch (k) {
        case FX_B: {
            int d = label_offset[v] - p - 4;
            if (d < -2048 || d > 2046) fail(1, "a jump of more than 2 KB in Thumb: a function too long (split it)");
            put16(cptr + p, 0xE000 | ((d >> 1) & 0x7FF));
            break;
        }
        case FX_BL: put_bl(cptr + p, label_offset[v] - p - 4); break;
        case FX_BW:
            put_bl(cptr + p, label_offset[v] - p - 4);
            image[cptr + p + 3] = image[cptr + p + 3] & 0xBF;      // b.w: bit 14 of the second halfword 0
            break;
        case FX_FUNC: put_bl(cptr + p, syms[v].offset - p - 4); break;
        case FX_FADDR: put32(cptr + p, (unsigned)(pe_base() + CODE_RVA + syms[v].offset + 1)); break;
        case FX_SYM: put32(cptr + p, (unsigned)(pe_base() + drva + syms[v].offset)); break;
        case FX_STR: put32(cptr + p, (unsigned)(pe_base() + drva + strs[v].offset)); break;
        case FX_EXT: put32(cptr + p, (unsigned)imports[import_of(v)].address); break;
        default: put32(cptr + p, (unsigned)imports[exit_import()].address);
        }
    }
}

// a word of the ELF at off: 4 bytes, in an ELF of 64 bits 8 (the upper half 0: every value here is below 4 GB)
void put_elf_word(int off, unsigned v) {
    put32(off, v);
    if (elf64()) put32(off + 4, 0);
}

// a program header of the ELF at place at: type, its place in the file and in memory (IMAGE_BASE + rva), its sizes in
// the file and in memory, flags (4 read, 2 write, 1 run); a page of 4 KB. ELF64 has the flags behind the type.
void elf_phdr(int at, unsigned type, int place, int rva, int filesz, int memsz, unsigned flags) {
    put32(at, type);
    int w = 4, f = at + 4;
    if (elf64()) {
        w = 8;
        put32(at + 4, flags);
        f = at + 8;
    }
    put_elf_word(f, (unsigned)place);
    put_elf_word(f + w, (unsigned)(IMAGE_BASE + rva));
    put_elf_word(f + 2 * w, (unsigned)(IMAGE_BASE + rva));
    put_elf_word(f + 3 * w, (unsigned)filesz);
    put_elf_word(f + 4 * w, (unsigned)memsz);
    if (elf64()) put_elf_word(f + 5 * w, 0x1000);
    else {
        put32(at + 24, flags);
        put32(at + 28, 0x1000);
    }
}

// an entry of the dynamic section at at: its tag and its value (a word each); the place behind it
int elf_dyn(int at, unsigned tag, unsigned v) {
    int w = 4;
    if (elf64()) w = 8;
    put_elf_word(at, tag);
    put_elf_word(at + w, v);
    return at + 2 * w;
}

// The layout of an ELF of Linux on x86, ARM (armhf), x64 or ARM64, then the fixups. Three pieces, each at the start of
// a page
// in the file and in memory (Linux maps the file by pages); the addresses are IMAGE_BASE + the place, as in an exe of
// Windows:
// 0:        the ELF header, 6 program headers, the name of the dynamic loader; at CODE_RVA the code (read, run)
// stack:    ELF64 (high_stack): the own stack, STACK_SIZE bytes, not in the file (read, write; a 7th program header)
// data:     the data (data_layout; read, write)
// dynamic:  the dynamic section (DT_NEEDED for each library, then where the tables are) | a slot of a word for each
//           import (the dynamic loader puts in its address: call [slot]) | the symbols (.dynsym: 0, then one for each
//           import) | the hash table (one bucket that chains them all) | a relocation for each slot | the names
//           (.dynstr: 0, the libraries, the functions)
// ELF64 (x64, ARM64): the words have 8 bytes, a symbol 24, a relocation 24 (with an addend: RELA).
void layout_elf() {
    data_layout();
    int dsize = data_size, dfile = data_file;
    int w = 4, eh = 52, ph = 32, ss = 16, rs = 8;   // a word, the ELF header, a program header, a symbol, a relocation
    if (elf64()) {
        w = 8;
        eh = 64;
        ph = 56;
        ss = 24;
        rs = 24;
    }
    int nd = dll_count, ni = import_count, ndyn = nd + 9;
    int slots = 2 * w * ndyn, symtab = slots + w * ni, hash = symtab + ss * (ni + 1), rel = hash + 4 * (ni + 4);
    int strtab = rel + rs * ni, isize = strtab + 1;
    // the places of the names in .dynstr (in name_place of a library, in hint of a function)
    for (int d = 0; d < nd; d++) {
        dlls[d].name_place = isize - strtab;
        isize += dll_name_length(d) + 1;
    }
    for (int i = 0; i < ni; i++) {
        imports[i].hint = isize - strtab;
        isize += import_name_length(i) + 1;
    }
    int csize = code_length, nph = 6 + high_stack();
    int drva = CODE_RVA + align(max1(csize), SECTION_ALIGN), dptr = drva;
    if (high_stack()) {
        stack_rva = drva;
        drva += STACK_SIZE;
    }
    int irva = drva + align(max1(dsize), SECTION_ALIGN), iptr = dptr + align(dfile, SECTION_ALIGN);
    data_rva = drva;
    image_length = iptr + isize;
    image = grow_bytes(0, image_length);
    // the ELF header: 32 bits (x64: 64), little endian, an executable for i386 (ARM: EABI 5 with the floating point in
    // its registers, as armhf is made; x64; ARM64), the program headers behind it
    const char *loader = "/lib/ld-linux.so.2";
    if (elf_arm()) loader = "/lib/ld-linux-armhf.so.3";
    if (elf64()) loader = "/lib64/ld-linux-x86-64.so.2";
    if (elf64() && arm64()) loader = "/lib/ld-linux-aarch64.so.1";
    int nloader = str_len(loader) + 1;
    put_hex(0, "7F 45 4C 46 01 01 01");
    if (elf64()) image[4] = 2;                      // ELFCLASS64
    put16(16, 2);                                   // ET_EXEC
    if (elf_arm()) {
        put16(18, 40);                              // EM_ARM
        put32(36, 0x05000400);                      // EF_ARM_EABI_VER5 | EF_ARM_ABI_FLOAT_HARD
    } else if (arm64()) put16(18, 183);             // EM_AARCH64
    else if (elf64()) put16(18, 62);                // EM_X86_64
    else put16(18, 3);                              // EM_386
    put32(20, 1);                                   // version
    put_elf_word(24, (unsigned)(IMAGE_BASE + CODE_RVA));    // the entry: the start of the program
    put_elf_word(24 + w, (unsigned)eh);                     // the place of the program headers
    int sizes = 24 + 3 * w + 4;                     // the size of this header, of a program header, their number
    put16(sizes, eh);
    put16(sizes + 2, ph);
    put16(sizes + 4, nph);
    int interp = eh + nph * ph;
    elf_phdr(eh, 3, interp, interp, nloader, nloader, 4);                     // PT_INTERP: the dynamic loader
    put_str(interp, loader);
    elf_phdr(eh + ph, 1, 0, 0, CODE_RVA + csize, CODE_RVA + csize, 5);       // PT_LOAD: the headers and the code
    int at = eh + 2 * ph;
    if (high_stack()) {
        elf_phdr(at, 1, dptr, stack_rva, 0, STACK_SIZE, 6);                   // PT_LOAD: the own stack
        at += ph;
    }
    elf_phdr(at, 1, dptr, drva, dfile, dsize, 6);                             // PT_LOAD: the data
    elf_phdr(at + ph, 1, iptr, irva, isize, isize, 6);                        // PT_LOAD: the dynamic part
    elf_phdr(at + 2 * ph, 2, iptr, irva, 2 * w * ndyn, 2 * w * ndyn, 6);      // PT_DYNAMIC
    elf_phdr(at + 3 * ph, 0x6474E551, 0, 0, 0, 0, 6);                         // PT_GNU_STACK: the stack does not run
    // the dynamic section: the libraries (DT_NEEDED), DT_HASH, DT_STRTAB, DT_SYMTAB, DT_STRSZ, DT_SYMENT, DT_REL,
    // DT_RELSZ, DT_RELENT (x64: DT_RELA, DT_RELASZ, DT_RELAENT), DT_NULL
    at = iptr;
    for (int d = 0; d < nd; d++) {
        at = elf_dyn(at, 1, (unsigned)dlls[d].name_place);
        if (dlls[d].token >= 0) put_text(iptr + strtab + dlls[d].name_place, dlls[d].token);
        else put_str(iptr + strtab + dlls[d].name_place, default_dll());
    }
    int base = IMAGE_BASE + irva;
    at = elf_dyn(at, 4, (unsigned)(base + hash));
    at = elf_dyn(at, 5, (unsigned)(base + strtab));
    at = elf_dyn(at, 6, (unsigned)(base + symtab));
    at = elf_dyn(at, 10, (unsigned)(isize - strtab));
    at = elf_dyn(at, 11, (unsigned)ss);
    int rel_tag = 17;
    if (elf64()) rel_tag = 7;
    at = elf_dyn(at, (unsigned)rel_tag, (unsigned)(base + rel));
    at = elf_dyn(at, (unsigned)(rel_tag + 1), (unsigned)(rs * ni));
    elf_dyn(at, (unsigned)(rel_tag + 2), (unsigned)rs);
    // each import: its slot, its symbol (global, a function, not in this file), its name, its relocation
    // (R_386_GLOB_DAT, R_ARM_GLOB_DAT, R_X86_64_GLOB_DAT, R_AARCH64_GLOB_DAT: the address of the symbol into the
    // slot). The code of x64 and ARM64 reaches the slot from rip, from the pc: its address is the place (as on Windows)
    int glob_dat = 6;
    if (elf_arm()) glob_dat = 21;
    if (arm64()) glob_dat = 1025;                   // R_AARCH64_GLOB_DAT
    for (int i = 0; i < ni; i++) {
        int slot = slots + w * i;
        imports[i].address = base + slot;
        if (elf64()) imports[i].address = irva + slot;
        int sym = iptr + symtab + ss * (i + 1), r = iptr + rel + rs * i;
        put32(sym, (unsigned)imports[i].hint);
        if (elf64()) image[sym + 4] = 0x12;
        else image[sym + 12] = 0x12;
        if (imports[i].name >= 0) put_text(iptr + strtab + imports[i].hint, imports[i].name);
        else put_str(iptr + strtab + imports[i].hint, hidden_name(imports[i].name));
        put_elf_word(r, (unsigned)(base + slot));
        if (elf64()) {
            put32(r + 8, (unsigned)glob_dat);
            put32(r + 12, (unsigned)(i + 1));
        } else put32(r + 4, (unsigned)(((i + 1) << 8) | glob_dat));
    }
    // the hash table: 1 bucket, ni + 1 symbols; the bucket starts at symbol 1, each one chains to the next
    put32(iptr + hash, 1);
    put32(iptr + hash + 4, (unsigned)(ni + 1));
    if (ni > 0) put32(iptr + hash + 8, 1);
    for (int i = 1; i < ni; i++) put32(iptr + hash + 12 + 4 * i, (unsigned)(i + 1));
    put_program(CODE_RVA, dptr);
    if (elf_arm()) elf_arm_fixups(CODE_RVA, drva);
    else if (arm64()) a64_fixups(CODE_RVA, drva);
    else x86_fixups(CODE_RVA, drva);
}

// ---------- the file: Mach-O (macOS on x64 and on Apple Silicon) ----------

// v as ULEB128 at at, written (writing 1) or only counted (writing 0): the place behind it
int macho_uleb(int at, unsigned v, int writing) {
    while (1) {
        int c = (int)(v & 127);
        v >>= 7;
        if (v != 0) c |= 128;
        if (writing) image[at] = c;
        at++;
        if (v == 0) return at;
    }
}

// The bind opcodes for dyld at at, written or only counted: for each import its library (the number of its
// LC_LOAD_DYLIB, from 1), its name with a "_" in front (as macOS names a function of C), a pointer, its slot in __got
// (segment 3, __DATA_CONST, 8 bytes each), bind; at the end done. The place behind them.
int macho_bind(int at, int writing) {
    for (int i = 0; i < import_count; i++) {
        int lib = imports[i].dll + 1;
        if (lib < 16) {
            if (writing) image[at] = 0x10 + lib;                  // BIND_OPCODE_SET_DYLIB_ORDINAL_IMM
            at++;
        } else {
            if (writing) image[at] = 0x20;                        // BIND_OPCODE_SET_DYLIB_ORDINAL_ULEB
            at = macho_uleb(at + 1, (unsigned)lib, writing);
        }
        if (writing) {
            image[at] = 0x40;                                   // BIND_OPCODE_SET_SYMBOL_TRAILING_FLAGS_IMM
            image[at + 1] = '_';
            if (imports[i].name >= 0) put_text(at + 2, imports[i].name);
            else put_str(at + 2, hidden_name(imports[i].name));
        }
        at += 2 + import_name_length(i) + 1;
        if (writing) {
            image[at] = 0x51;                                   // BIND_OPCODE_SET_TYPE_IMM: a pointer
            image[at + 1] = 0x73;                               // BIND_OPCODE_SET_SEGMENT_AND_OFFSET_ULEB: 3
        }
        at = macho_uleb(at + 2, (unsigned)(8 * i), writing);
        if (writing) image[at] = 0x90;                            // BIND_OPCODE_DO_BIND
        at++;
    }
    if (writing) image[at] = 0;                                   // BIND_OPCODE_DONE
    return at + 1;
}

// a 64-bit value at off whose upper half is 0 (every address here is below 4 GB)
void put64(int off, unsigned v) {
    put32(off, v);
    put32(off + 4, 0);
}

// the address of place rva in a Mach-O at off: IMAGE_BASE + rva on Intel; on Apple Silicon 4 GB + rva (behind the
// __PAGEZERO of 4 GB; dyld moves the program anyway, PIE)
void macho_address(int off, int rva) {
    if (arm64()) {
        put32(off, (unsigned)rva);
        put32(off + 4, 1);
    } else put64(off, (unsigned)(IMAGE_BASE + rva));
}

// a load command LC_SEGMENT_64 at at: its name, its place in memory (IMAGE_BASE + rva) and in the file, the rights
// (1 read, 2 write, 4 run) and the number of its sections (each one behind it, 80 bytes); the place behind it
int macho_segment(int at, const char *name, int rva, int vmsize, int place, int filesize, int prot, int nsects) {
    put32(at, 0x19);
    put32(at + 4, (unsigned)(72 + 80 * nsects));
    put_str(at + 8, name);
    if (rva >= 0) macho_address(at + 24, rva);
    put64(at + 32, (unsigned)vmsize);
    put64(at + 40, (unsigned)place);
    put64(at + 48, (unsigned)filesize);
    put32(at + 56, (unsigned)prot);
    put32(at + 60, (unsigned)prot);
    put32(at + 64, (unsigned)nsects);
    return at + 72;
}

// a section at at: its name and that of its segment, its address (IMAGE_BASE + rva), size and place in the file, the
// alignment (a power of 2), its flags and reserved1 (__got: the first entry of it in the indirect table)
int macho_section(int at, const char *name, const char *seg, int rva, int size, int place, int align2, unsigned flags) {
    put_str(at, name);
    put_str(at + 16, seg);
    macho_address(at + 32, rva);
    put64(at + 40, (unsigned)size);
    put32(at + 48, (unsigned)place);
    put32(at + 52, (unsigned)align2);
    put32(at + 64, flags);
    return at + 80;
}

// The layout of a Mach-O of macOS on x64 (made like macos/mkmacho.py), then the fixups. The addresses are those of the
// ELF of Linux, IMAGE_BASE + the place, and the program stays there (no PIE, a __PAGEZERO of only 4 MB: every
// address of the program is below 4 GB, as its 32-bit pointers want it). Each segment at the start of a page in the
// file and in memory:
// __PAGEZERO  0 .. IMAGE_BASE: nothing (a null pointer faults)
// __TEXT      the header, the load commands; at CODE_RVA the code (the start of the program is LC_MAIN)
// __STACK     the own stack (high_stack), STACK_SIZE bytes, not in the file
// __DATA_CONST  __got: a slot of 8 bytes for each import, filled in by dyld (call [rip + slot]); read only after that
// __DATA      the data (data_layout); its arrays without a value are not in the file
// __LINKEDIT  the bind opcodes | the symbols (an undefined one for each import, 16 bytes) | the indirect table (its
//             symbol for each slot) | the names (" ", then "_name" of each import)
// On Apple Silicon (macos-arm64) the same with what macOS wants there: a __PAGEZERO of 4 GB (the program from 4 GB on),
// pages of 16 KB, PIE (dyld puts it where it wants: the code reaches everything relative to the pc, a pointer is an
// offset to the start, x28), LC_BUILD_VERSION, and between __DATA and __LINKEDIT the zerofill segment __HEAP at
// MACHO_HEAP for the heap (mmap with MAP_FIXED there; the program, its data and its heap within 1.5 GB of the start:
// dyld's shared cache lies 2 GB above it). The file is unsigned: codesign -s - signs it (it puts LC_CODE_SIGNATURE in
// the room behind the load commands and the signature behind __LINKEDIT).
enum { MACHO_HEAP = 0x10000000, MACHO_HEAP_SIZE = 0x50000000 };

void layout_macho() {
    data_layout();
    int apple_arm = arm64(), page = SECTION_ALIGN;
    if (apple_arm) page = 0x4000;
    int dsize = data_size, dfile = data_file, ni = import_count, nd = dll_count;
    int csize = code_length;
    int grva = align(CODE_RVA + max1(csize), page), gsize = align(max1(8 * ni), page), gptr = grva;
    stack_rva = grva;
    grva += STACK_SIZE;
    int drva = grva + gsize, dptr = gptr + gsize;
    int lrva = drva + align(max1(dsize), page), lptr = dptr + align(max1(dfile), page);
    if (apple_arm) {
        if (lrva > MACHO_HEAP) fail(1, "macOS on Apple Silicon: the code and the data reach the heap at 256 MB");
        lrva = MACHO_HEAP + MACHO_HEAP_SIZE;
    }
    data_rva = drva;
    // __LINKEDIT: its pieces and their sizes
    int bind = 0, bsize = align(macho_bind(0, 0), 8);
    int syms_at = bsize, ind = syms_at + 16 * ni, str = align(ind + 4 * ni, 8), ssize = 2;
    for (int i = 0; i < ni; i++) ssize += 1 + import_name_length(i) + 1;
    int lsize = str + align(ssize, 8);
    image_length = lptr + lsize;
    image = grow_bytes(0, image_length);
    // the header: MH_MAGIC_64, x86_64 (all of its models) or ARM64, an executable; MH_NOUNDEFS | MH_DYLDLINK |
    // MH_TWOLEVEL, on ARM64 MH_PIE too
    put32(0, 0xFEEDFACF);
    put32(12, 2);
    if (apple_arm) {
        put32(4, 0x0100000C);
        put32(24, 0x200085);
    } else {
        put32(4, 0x01000007);
        put32(8, 3);
        put32(24, 0x85);
    }
    int at = 32;
    at = macho_segment(at, "__PAGEZERO", -1, IMAGE_BASE, 0, 0, 0, 0);
    if (apple_arm) {
        put32(at - 72 + 32, 0);                                 // vmsize 4 GB
        put32(at - 72 + 36, 1);
    }
    at = macho_segment(at, "__TEXT", 0, stack_rva, 0, stack_rva, 5, 1);
    at = macho_section(at, "__text", "__TEXT", CODE_RVA, csize, CODE_RVA, 4, 0x80000400);
    at = macho_segment(at, "__STACK", stack_rva, STACK_SIZE, 0, 0, 3, 0);
    at = macho_segment(at, "__DATA_CONST", grva, gsize, gptr, gsize, 3, 1);
    at = macho_section(at, "__got", "__DATA_CONST", grva, 8 * ni, gptr, 3, 6);         // S_NON_LAZY_SYMBOL_POINTERS
    at = macho_segment(at, "__DATA", drva, align(max1(dsize), page), dptr, dfile, 3, 0);
    if (apple_arm) at = macho_segment(at, "__HEAP", MACHO_HEAP, MACHO_HEAP_SIZE, 0, 0, 3, 0);
    at = macho_segment(at, "__LINKEDIT", lrva, align(lsize, page), lptr, lsize, 1, 0);
    // LC_DYLD_INFO_ONLY: only the bind opcodes (no rebase: the program stays at its place; no lazy binding)
    put32(at, 0x80000022);
    put32(at + 4, 48);
    put32(at + 16, (unsigned)(lptr + bind));
    put32(at + 20, (unsigned)bsize);
    at += 48;
    // LC_SYMTAB, LC_DYSYMTAB (the undefined symbols 0 .. ni - 1, the indirect table of __got)
    put32(at, 2);
    put32(at + 4, 24);
    put32(at + 8, (unsigned)(lptr + syms_at));
    put32(at + 12, (unsigned)ni);
    put32(at + 16, (unsigned)(lptr + str));
    put32(at + 20, (unsigned)align(ssize, 8));
    at += 24;
    put32(at, 0xB);
    put32(at + 4, 80);
    put32(at + 24, 0);
    put32(at + 28, (unsigned)ni);
    put32(at + 56, (unsigned)(lptr + ind));
    put32(at + 60, (unsigned)ni);
    at += 80;
    // LC_LOAD_DYLINKER: /usr/lib/dyld; LC_MAIN: the start of the program, the stack as macOS gives it
    put32(at, 0xE);
    put32(at + 4, 32);
    put32(at + 8, 12);
    put_str(at + 12, "/usr/lib/dyld");
    at += 32;
    put32(at, 0x80000028);
    put32(at + 4, 24);
    put64(at + 8, CODE_RVA);
    at += 24;
    // LC_BUILD_VERSION (Apple Silicon): macOS, from 11.0 on, no tools
    if (apple_arm) {
        put32(at, 0x32);
        put32(at + 4, 24);
        put32(at + 8, 1);
        put32(at + 12, 0xB0000);
        put32(at + 16, 0xB0000);
        at += 24;
    }
    // LC_LOAD_DYLIB for each library, the libSystem first (its number in the bind opcodes: d + 1)
    for (int d = 0; d < nd; d++) {
        int n = dll_name_length(d), size = align(24 + n + 1, 8);
        put32(at, 0xC);
        put32(at + 4, (unsigned)size);
        put32(at + 8, 24);
        put32(at + 12, 2);
        put32(at + 16, 0x10000);
        put32(at + 20, 0x10000);
        if (dlls[d].token >= 0) put_text(at + 24, dlls[d].token);
        else put_str(at + 24, default_dll());
        at += size;
    }
    if (at > CODE_RVA) fail(1, "macOS: more libraries than the header of the Mach-O has room for");
    // the number of the load commands: 6 segments (with __STACK), dyld info, symtab, dysymtab, dylinker, main, the
    // libraries; on Apple Silicon also __HEAP and the build version
    put32(16, (unsigned)(11 + 2 * apple_arm + nd));
    put32(20, (unsigned)(at - 32));
    // __LINKEDIT: the bind opcodes, the symbols (n_strx, N_UNDF | N_EXT, its library in the upper byte of n_desc), the
    // indirect table, the names
    macho_bind(lptr + bind, 1);
    image[lptr + str] = ' ';
    int name = 2;
    for (int i = 0; i < ni; i++) {
        int sym = lptr + syms_at + 16 * i;
        put32(sym, (unsigned)name);
        image[sym + 4] = 1;
        put16(sym + 6, (imports[i].dll + 1) << 8);
        put32(lptr + ind + 4 * i, (unsigned)i);
        image[lptr + str + name] = '_';
        if (imports[i].name >= 0) put_text(lptr + str + name + 1, imports[i].name);
        else put_str(lptr + str + name + 1, hidden_name(imports[i].name));
        name += 1 + import_name_length(i) + 1;
        imports[i].address = grva + 8 * i;
    }
    put_program(CODE_RVA, dptr);
    if (apple_arm) a64_fixups(CODE_RVA, drva);
    else x86_fixups(CODE_RVA, drva);
}

// ---------- the file: the boards (the Picos, the ESP32 and the ESP32-S3, RISC-V) ----------

// The bytes for the RAM of the programs of the console of the Pico or the Pico 2: the code from 0x20000000, the data
// behind it (from a multiple of 4): the globals with their values, the strings, the arrays with values, one piece;
// the other arrays behind them are not in the file (they would be zeros only): the start of the program sets them to
// 0. The console (and F9 of Asmonite) puts them there; the stack of the program comes down from the end of that RAM (the Pico: 0x20030000,
// the Pico 2: 0x20070000): 16 KB of it stay free for the stack.
void layout_pico() {
    int csize = align(code_length, 4), dsize = 0;
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_GLOBAL) {
            syms[i].offset = dsize;
            dsize += 4;
        }
    }
    for (int i = 0; i < string_count; i++) {
        strs[i].offset = dsize;
        dsize += toks[strs[i].token].length + 1;
    }
    dsize = align(place_valued_arrays(dsize), 4);
    for (int i = 0; i < sym_total; i++) {
        if (zero_array(i) && syms[i].type != TY_PCHAR) {
            syms[i].offset = dsize;
            dsize += zero_array_bytes(i, 4);
        }
    }
    for (int i = 0; i < sym_total; i++) {
        if (zero_array(i) && syms[i].type == TY_PCHAR) {
            syms[i].offset = dsize;
            dsize += syms[i].count;
        }
    }
    dsize = align(dsize, 4);
    // the arrays without values are not in the file: the start of the program sets them to 0 (thumb_program_start)
    int init = dsize;
    for (int i = 0; i < sym_total; i++) {
        if (zero_array(i) && syms[i].offset < init) init = syms[i].offset;
    }
    int room = 0x2C000;                 // the Pico: 192 KB less 16 KB for the stack
    if (target == TARGET_PICO2) room = 0x6C000;     // the Pico 2: 448 KB less 16 KB
    if (csize + dsize > room) {
        msg_start();
        msg_str("the program (code ");
        msg_number((csize + 1023) / 1024);
        msg_str(" KB, data ");
        msg_number((dsize + 1023) / 1024);
        msg_str(" KB) does not fit into the RAM of the programs of the ");
        msg_str(target_name(target));
        msg_str(" (");
        msg_number(room / 1024);
        msg_str(" KB and the stack)");
        fail(1, message);
    }
    data_rva = csize;
    image_length = csize + init;
    image = grow_bytes(0, image_length);
    for (int i = 0; i < code_length; i++) image[i] = program_code[i];
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_GLOBAL) put32(csize + syms[i].offset, (unsigned)syms[i].value);
    }
    for (int i = 0; i < string_count; i++) put_text(csize + strs[i].offset, strs[i].token);
    put_valued_arrays(csize);
    // the jumps (b: from the instruction + 4, +-2 KB), the calls (bl), the addresses in the words of the code
    for (int i = 0; i < fixup_count; i++) {
        int p = fixups[i].offset, k = fixups[i].kind, v = fixups[i].target;
        switch (k) {
        case FX_B: {
            int d = label_offset[v] - p - 4;
            if (d < -2048 || d > 2046) fail(1, "a jump of more than 2 KB on the board: a function too long (split it)");
            put16(p, 0xE000 | ((d >> 1) & 0x7FF));
            break;
        }
        case FX_BL: put_bl(p, label_offset[v] - p - 4); break;
        case FX_FUNC: put_bl(p, syms[v].offset - p - 4); break;
        case FX_FADDR: put32(p, (unsigned)(PICO_RAM + syms[v].offset + 1)); break;     // + 1: Thumb
        case FX_SYM: put32(p, (unsigned)(PICO_RAM + csize + syms[v].offset)); break;
        case FX_BSS:
            if (v == 0) put32(p, (unsigned)(PICO_RAM + csize + init));
            else put32(p, (unsigned)(PICO_RAM + csize + dsize));
            break;
        default: put32(p, (unsigned)(PICO_RAM + csize + strs[v].offset));
        }
    }
    // the map: where the code and the data go (one piece)
    map_str("load ");
    map_address(0);
    map_str(" 0 ");
    map_int(image_length);
    map_newline();
}

// ESP32: the code for the IRAM from 0x40080000 (76 KB: from 0x40093000 the WiFi service and the console), the data
// for the DRAM from 0x3FFB0000 (60 KB): the globals, the strings, the arrays with values, the others (0:
// not in the file, the start of the program sets them to 0). The file has both, the code first (at a multiple of 4); the map says where each one goes (two lines load). The
// console (and F9 of Asmonite) puts them there, as abelle_esp32 makes them. The ESP32-S3 the same: the code from
// 0x40378000 (96 KB), the data from 0x3FCA0000 (60 KB; below 0x3FCB0000 the stack, above it the WiFi service).
void layout_esp32() {
    int csize = align(code_length, 4), dsize = 0;
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_GLOBAL) {
            syms[i].offset = dsize;
            dsize += 4;
        }
    }
    for (int i = 0; i < string_count; i++) {
        strs[i].offset = dsize;
        dsize += toks[strs[i].token].length + 1;
    }
    dsize = align(place_valued_arrays(dsize), 4);
    // the arrays are not in the file: the start of the program sets them to 0 (xtensa_program_start); the file has
    // the data up to them, at least a word
    int init = dsize;
    if (init == 0) init = 4;
    for (int i = 0; i < sym_total; i++) {
        if (zero_array(i) && syms[i].type != TY_PCHAR) {
            syms[i].offset = dsize;
            dsize += zero_array_bytes(i, 4);
        }
    }
    for (int i = 0; i < sym_total; i++) {
        if (zero_array(i) && syms[i].type == TY_PCHAR) {
            syms[i].offset = dsize;
            dsize += syms[i].count;
        }
    }
    dsize = align(dsize, 4);
    if (dsize < init) dsize = init;
    // the ESP32: the code up to the WiFi service (0x40093000, 76 KB); the ESP32-S3: up to its data (96 KB); the data
    // of both up to the stack (60 KB)
    int croom = 0x13000;
    if (target == TARGET_ESP32S3) croom = 0x18000;
    if (csize > croom || dsize > 0xF000) {
        msg_start();
        msg_str("the program (code ");
        msg_number((csize + 1023) / 1024);
        msg_str(" KB, data ");
        msg_number((dsize + 1023) / 1024);
        msg_str(" KB) does not fit into the RAM of the programs of the ");
        msg_str(target_name(target));
        msg_str(" (code ");
        msg_number(croom / 1024);
        msg_str(" KB, data 60 KB)");
        fail(1, message);
    }
    data_rva = esp_dram() - esp_iram();
    image_length = csize + init;
    image = grow_bytes(0, image_length);
    for (int i = 0; i < code_length; i++) image[i] = program_code[i];
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_GLOBAL) put32(csize + syms[i].offset, (unsigned)syms[i].value);
    }
    for (int i = 0; i < string_count; i++) put_text(csize + strs[i].offset, strs[i].token);
    put_valued_arrays(csize);
    // the jumps (j: from the instruction + 4), the calls (call0: from its word + 4, in words), the literals that are
    // addresses in the data
    for (int i = 0; i < fixup_count; i++) {
        int p = fixups[i].offset, k = fixups[i].kind, v = fixups[i].target;
        switch (k) {
        case FX_B: put24(p, 6 | (((label_offset[v] - p - 4) & 0x3FFFF) << 6)); break;
        case FX_FUNC: put24(p, 5 | ((((syms[v].offset - ((p & ~3) + 4)) >> 2) & 0x3FFFF) << 6)); break;
        case FX_FADDR: put32(p, (unsigned)(esp_iram() + syms[v].offset)); break;
        case FX_SYM: put32(p, (unsigned)(esp_dram() + syms[v].offset)); break;
        case FX_BSS:
            if (v == 0) put32(p, (unsigned)(esp_dram() + init));
            else put32(p, (unsigned)(esp_dram() + dsize));
            break;
        default: put32(p, (unsigned)(esp_dram() + strs[v].offset));
        }
    }
    // the map: where the code and the data go
    map_str("load ");
    map_address(0);
    map_str(" 0 ");
    map_int(csize);
    map_newline();
    map_str("load ");
    map_address(data_rva);
    map_str(" ");
    map_int(csize);
    map_str(" ");
    map_int(init);
    map_newline();
}

// the word at off of the image
unsigned get32(int off) {
    unsigned v = 0;
    for (int i = 0; i < 4; i++) v = v | ((unsigned)(image[off + i] & 255) << (8 * i));
    return v;
}

// the jal at off to off + d (+-1 MB): its offset into the word, its rd stays
void put_jal(int off, int d) {
    if (d < -1048576 || d > 1048574) fail(1, "a jump of more than 1 MB");
    unsigned w = (get32(off) & 0xFFF) | ((unsigned)((d >> 20) & 1) << 31) | ((unsigned)((d >> 1) & 0x3FF) << 21) |
                 ((unsigned)((d >> 11) & 1) << 20) | ((unsigned)((d >> 12) & 0xFF) << 12);
    put32(off, w);
}

// the lui and the addi at off: the address v (their register stays)
void put_address(int off, unsigned v) {
    unsigned rd = get32(off) & 0xF80;
    int lo = (int)(v & 0xFFF);
    if (lo >= 2048) lo -= 4096;
    put32(off, ((v - (unsigned)lo) & 0xFFFFF000) | rd | 0x37);
    put32(off + 4, ((unsigned)(lo & 0xFFF) << 20) | (rd << 8) | rd | 0x13);
}

// The bytes for the RAM of the programs of the console of the ESP32-C3 (from 0x40380000) or the ESP32-S31 (from
// 0x2F000000), as abelle_riscv makes them: the code, the data behind it (from a multiple of 4): the globals with
// their values, the strings, the arrays with values, one piece; the others behind them are not in the file: the
// start sets them to 0. The console (and F9 of Asmonite) puts them there; the stack of the program comes down from the end of
// that RAM.
void layout_riscv() {
    int csize = align(code_length, 4), dsize = 0;
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_GLOBAL) {
            syms[i].offset = dsize;
            dsize += 4;
        }
    }
    for (int i = 0; i < string_count; i++) {
        strs[i].offset = dsize;
        dsize += toks[strs[i].token].length + 1;
    }
    dsize = align(place_valued_arrays(dsize), 4);
    int init = dsize;
    for (int i = 0; i < sym_total; i++) {
        if (zero_array(i) && syms[i].type != TY_PCHAR) {
            syms[i].offset = dsize;
            dsize += zero_array_bytes(i, 4);
        }
    }
    for (int i = 0; i < sym_total; i++) {
        if (zero_array(i) && syms[i].type == TY_PCHAR) {
            syms[i].offset = dsize;
            dsize += syms[i].count;
        }
    }
    dsize = align(dsize, 4);
    if (csize + dsize > rv_room()) {
        msg_start();
        msg_str("the program (code ");
        msg_number((csize + 1023) / 1024);
        msg_str(" KB, data ");
        msg_number((dsize + 1023) / 1024);
        msg_str(" KB) does not fit into the RAM of the programs of the ");
        msg_str(target_name(target));
        msg_str(" (");
        msg_number(rv_room() / 1024);
        msg_str(" KB and the stack)");
        fail(1, message);
    }
    data_rva = csize;
    image_length = csize + init;
    image = grow_bytes(0, image_length);
    for (int i = 0; i < code_length; i++) image[i] = program_code[i];
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_GLOBAL) put32(csize + syms[i].offset, (unsigned)syms[i].value);
    }
    for (int i = 0; i < string_count; i++) put_text(csize + strs[i].offset, strs[i].token);
    put_valued_arrays(csize);
    // the jumps and calls (jal), the addresses in the data (lui and addi)
    unsigned data = (unsigned)(rv_base() + csize);
    for (int i = 0; i < fixup_count; i++) {
        int p = fixups[i].offset, k = fixups[i].kind, v = fixups[i].target;
        switch (k) {
        case FX_B: put_jal(p, label_offset[v] - p); break;
        case FX_FUNC: put_jal(p, syms[v].offset - p); break;
        case FX_FADDR: put_address(p, (unsigned)(rv_base() + syms[v].offset)); break;
        case FX_SYM: put_address(p, data + (unsigned)syms[v].offset); break;
        case FX_BSS:
            if (v == 0) put_address(p, data + (unsigned)init);
            else put_address(p, data + (unsigned)dsize);
            break;
        default: put_address(p, data + (unsigned)strs[v].offset);
        }
    }
    // the map: where the code and the data go (one piece)
    map_str("load ");
    map_address(0);
    map_str(" 0 ");
    map_int(image_length);
    map_newline();
}

// ---------- the module of WebAssembly (wasm32-wasi) ----------
// The sections: the types (() -> i32 of the functions of the program, () -> () of _start, those of the imports), the
// imports (proc_exit first: _start calls it), the functions, the memory, the global $sp, the exports (memory, _start),
// the code, the data. The data in the memory from WASM_DATA on: the globals, the strings, then the arrays (0, not in
// the file); the stack above them. A size in front of a section or a function is a LEB128 of 5 bytes, put in behind
// it.

char *wasm_file = 0;
int wasm_length = 0;
// the number of each symbol in the module: an import, a function (by the number of the symbol)
int *wasm_index = 0;
// the types: n parameters, with a value or not, as 2 n + value (+ 256 << i: parameter i an i64)
int *wasm_types = 0, wasm_type_count = 0;
// the imports: their symbol (-1: proc_exit, which the program does not declare)
int *wasm_imports = 0, wasm_import_count = 0;

void wasm_out(int c) {
    wasm_file = ensure_room_byte(wasm_file, wasm_length);
    wasm_file[wasm_length] = c;
    wasm_length++;
}

void wasm_out_uleb(unsigned v) {
    while (v >= 128) {
        wasm_out((int)(v & 127) | 128);
        v >>= 7;
    }
    wasm_out((int)v);
}

// n bytes at s with their length in front of them (a name)
void wasm_out_name(const char *s, int n) {
    wasm_out_uleb((unsigned)n);
    for (int i = 0; i < n; i++) wasm_out(s[i]);
}

// the place of a size of 5 bytes, put in by wasm_size_end
int wasm_size_start() {
    for (int i = 0; i < 5; i++) wasm_out(0);
    return wasm_length;
}

void wasm_size_end(int at) {
    wasm_put_leb5(wasm_file, at - 5, (unsigned)(wasm_length - at));
}

// the number of the type 2 n + value (new behind the others)
int wasm_type(int key) {
    for (int i = 0; i < wasm_type_count; i++) {
        if (wasm_types[i] == key) return i;
    }
    wasm_types = ensure_room_int(wasm_types, wasm_type_count);
    wasm_types[wasm_type_count] = key;
    wasm_type_count++;
    return wasm_type_count - 1;
}

void wasm_add_import(int s) {
    wasm_imports = ensure_room_int(wasm_imports, wasm_import_count);
    wasm_imports[wasm_import_count] = s;
    if (s >= 0) wasm_index[s] = wasm_import_count;
    wasm_import_count++;
}

void layout_wasm() {
    // the data: as on RISC-V
    int dsize = 0;
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_GLOBAL) {
            syms[i].offset = dsize;
            dsize += 4;
        }
    }
    for (int i = 0; i < string_count; i++) {
        strs[i].offset = dsize;
        dsize += toks[strs[i].token].length + 1;
    }
    dsize = align(place_valued_arrays(dsize), 4);
    int init = dsize;
    for (int i = 0; i < sym_total; i++) {
        if (zero_array(i) && syms[i].type != TY_PCHAR) {
            syms[i].offset = dsize;
            dsize += zero_array_bytes(i, 4);
        }
    }
    for (int i = 0; i < sym_total; i++) {
        if (zero_array(i) && syms[i].type == TY_PCHAR) {
            syms[i].offset = dsize;
            dsize += syms[i].count;
        }
    }
    data_rva = WASM_DATA;
    int stack_top = align(WASM_DATA + dsize, 16) + WASM_STACK;
    image_length = init;
    image = grow_bytes(0, init + 1);
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_GLOBAL) put32(syms[i].offset, (unsigned)syms[i].value);
    }
    for (int i = 0; i < string_count; i++) put_text(strs[i].offset, strs[i].token);
    put_valued_arrays(0);
    // the numbers of the symbols: proc_exit the import 0 (the one of the program if it declares it), the functions
    // without a body that the program calls behind it, then _start and the functions of the program
    for (int i = 0; i < sym_total; i++) {
        wasm_index = ensure_room_int(wasm_index, i);
        wasm_index[i] = -1;
    }
    int exit_sym = -1;
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_EXTERN && tok_is(syms[i].name, exit_name())) exit_sym = i;
    }
    wasm_add_import(exit_sym);
    for (int i = 0; i < fixup_count; i++) {
        int v = fixups[i].target;
        if (fixups[i].kind == FX_EXT && wasm_index[v] < 0) wasm_add_import(v);
    }
    for (int f = 0; f < wasm_func_count; f++) {
        if (wasm_func_sym[f] >= 0) wasm_index[wasm_func_sym[f]] = wasm_import_count + f;
    }
    // the numbers and addresses into the code
    for (int i = 0; i < fixup_count; i++) {
        int p = fixups[i].offset, k = fixups[i].kind, v = fixups[i].target;
        unsigned a = 0;
        if (k == FX_FUNC || k == FX_EXT) a = (unsigned)wasm_index[v];
        else if (k == FX_FADDR) a = (unsigned)(wasm_index[v] - wasm_import_count + 1);     // its place in the table
        else if (k == FX_SYM) a = (unsigned)(WASM_DATA + syms[v].offset);
        else if (k == FX_STR) a = (unsigned)(WASM_DATA + strs[v].offset);
        wasm_put_leb5(program_code, p, a);
    }
    // the types: of the functions of the program, of _start, of the imports
    wasm_type(1);
    wasm_type(0);
    for (int i = 0; i < wasm_import_count; i++) {
        int s = wasm_imports[i];
        if (s < 0) wasm_type(2);
        else wasm_type(wasm_import_key(s));
    }
    // the magic number and the version 1
    wasm_length = 0;
    wasm_out(0);
    wasm_out('a');
    wasm_out('s');
    wasm_out('m');
    wasm_out(1);
    wasm_out(0);
    wasm_out(0);
    wasm_out(0);
    // 1: the types (60, the parameters, the values)
    wasm_out(1);
    int at = wasm_size_start();
    wasm_out_uleb((unsigned)wasm_type_count);
    for (int i = 0; i < wasm_type_count; i++) {
        int n = (wasm_types[i] & 255) / 2;
        wasm_out(0x60);
        wasm_out_uleb((unsigned)n);
        for (int j = 0; j < n; j++) {
            if ((wasm_types[i] >> (8 + j)) & 1) wasm_out(0x7E);       // i64
            else wasm_out(0x7F);
        }
        if (wasm_types[i] & 1) {
            wasm_out(1);
            wasm_out(0x7F);
        } else wasm_out(0);
    }
    wasm_size_end(at);
    // 2: the imports (the module, the name, a function of its type)
    wasm_out(2);
    at = wasm_size_start();
    wasm_out_uleb((unsigned)wasm_import_count);
    for (int i = 0; i < wasm_import_count; i++) {
        int s = wasm_imports[i], d = -1;
        if (s >= 0) d = syms[s].dll;
        if (d >= 0 && !is_kernel32(d)) wasm_out_name(tok_text(d), toks[d].length);
        else wasm_out_name((char *)default_dll(), str_len(default_dll()));
        if (s >= 0) {
            wasm_out_name(tok_text(syms[s].name), toks[syms[s].name].length);
            wasm_out(0);
            wasm_out_uleb((unsigned)wasm_type(wasm_import_key(s)));
        } else {
            wasm_out_name((char *)exit_name(), str_len(exit_name()));
            wasm_out(0);
            wasm_out_uleb((unsigned)wasm_type(2));
        }
    }
    wasm_size_end(at);
    // 3: the functions (their types)
    wasm_out(3);
    at = wasm_size_start();
    wasm_out_uleb((unsigned)wasm_func_count);
    for (int f = 0; f < wasm_func_count; f++) {
        if (wasm_func_sym[f] < 0) wasm_out(1);
        else wasm_out(0);
    }
    wasm_size_end(at);
    if (wasm_table) {
        // 4: the table of the functions (funcref; place 0 empty: NULL, then each function at its number + 1)
        wasm_out(4);
        at = wasm_size_start();
        wasm_out(1);
        wasm_out(0x70);
        wasm_out(0);
        wasm_out_uleb((unsigned)(wasm_func_count + 1));
        wasm_size_end(at);
    }
    // 5: the memory (its pages of 64 KB at the start)
    wasm_out(5);
    at = wasm_size_start();
    wasm_out(1);
    wasm_out(0);
    wasm_out_uleb((unsigned)((stack_top + 65535) / 65536));
    wasm_size_end(at);
    // 6: the global $sp (i32, mutable, the top of the stack)
    wasm_out(6);
    at = wasm_size_start();
    wasm_out(1);
    wasm_out(0x7F);
    wasm_out(1);
    wasm_out(0x41);                                 // i32.const the top (5 bytes)
    for (int i = 0; i < 5; i++) wasm_out(0);
    wasm_put_leb5(wasm_file, wasm_length - 5, (unsigned)stack_top);
    wasm_out(0x0B);
    wasm_size_end(at);
    // 7: the exports: memory, _start
    wasm_out(7);
    at = wasm_size_start();
    wasm_out(2);
    wasm_out_name("memory", 6);
    wasm_out(2);
    wasm_out(0);
    wasm_out_name("_start", 6);
    wasm_out(0);
    wasm_out_uleb((unsigned)wasm_import_count);
    wasm_size_end(at);
    if (wasm_table) {
        // 9: the elements of the table: from place 1 on each function (i32.const 1)
        wasm_out(9);
        at = wasm_size_start();
        wasm_out(1);
        wasm_out(0);
        wasm_out(0x41);
        wasm_out(1);
        wasm_out(0x0B);
        wasm_out_uleb((unsigned)wasm_func_count);
        for (int f = 0; f < wasm_func_count; f++) wasm_out_uleb((unsigned)(wasm_import_count + f));
        wasm_size_end(at);
    }
    // 10: the code of each function, its size in front of it
    wasm_out(10);
    at = wasm_size_start();
    wasm_out_uleb((unsigned)wasm_func_count);
    for (int f = 0; f < wasm_func_count; f++) {
        int end = code_length;
        if (f + 1 < wasm_func_count) end = wasm_func_start[f + 1];
        int body = wasm_size_start();
        for (int i = wasm_func_start[f]; i < end; i++) wasm_out(program_code[i]);
        wasm_size_end(body);
    }
    wasm_size_end(at);
    // 11: the data (one piece at WASM_DATA)
    wasm_out(11);
    at = wasm_size_start();
    wasm_out(1);
    wasm_out(0);
    wasm_out(0x41);
    for (int i = 0; i < 5; i++) wasm_out(0);
    wasm_put_leb5(wasm_file, wasm_length - 5, (unsigned)WASM_DATA);
    wasm_out(0x0B);
    wasm_out_uleb((unsigned)init);
    for (int i = 0; i < init; i++) wasm_out(image[i]);
    wasm_size_end(at);
}

// ---------- writing the output, main ----------

// n bytes at data into the file name (all or nothing: else the file is not whole, a full disk)
void write_file(char *name, char *data, int n) {
    unsigned h = sys_open(name, 1);
    if (h == INVALID_HANDLE) file_error(name, "cannot be written");
    if (!sys_write(h, data, n)) file_error(name, "cannot be written");
    sys_close(h);
}

void write_output() {
    if (wasm()) {
        layout_wasm();
        map_globals();
        write_file(output_name, wasm_file, wasm_length);
        if (map_name[0] != 0) write_file(map_name, map_text, map_length);
        return;
    }
    if (riscv()) {
        layout_riscv();
        map_globals();
        write_file(output_name, image, image_length);
        if (map_name[0] != 0) write_file(map_name, map_text, map_length);
        return;
    }
    if (xtensa()) {
        layout_esp32();
        map_globals();
        write_file(output_name, image, image_length);
        if (map_name[0] != 0) write_file(map_name, map_text, map_length);
        return;
    }
    if (pico()) {
        layout_pico();
        map_globals();
        write_file(output_name, image, image_length);
        if (map_name[0] != 0) write_file(map_name, map_text, map_length);
        return;
    }
    // the DLLs in the order of their first function, kernel32.dll first; their functions DLL by DLL, and ExitProcess
    // (kernel32.dll) for the end of the program. Linux: the libraries, libc.so.6 first, and exit of the libc.
    dll_number(-1);
    for (int i = 0; i < sym_total; i++) {
        if (syms[i].kind == SK_EXTERN) dll_number(syms[i].dll);
    }
    for (int d = 0; d < dll_count; d++) {
        for (int i = 0; i < sym_total; i++) {
            if (syms[i].kind == SK_EXTERN && same_dll(syms[i].dll, dlls[d].token)) add_import(syms[i].name, d);
        }
        if (d == 0 && exit_import() < 0) add_import(-1, 0);
        if (d == 0 && elf64() && hidden_import(-2) < 0) add_import(-2, 0);
    }
    if (elf()) layout_elf();
    else if (macos()) layout_macho();
    else layout();
    map_globals();
    write_file(output_name, image, image_length);
    if (map_name[0] != 0) write_file(map_name, map_text, map_length);
}

// args -> source -> tokens -> symbols -> code -> .exe (+ map)

int main() {
    get_args();
    read_source();
    lex();
    if (gui && !windows()) fail(gui_line, "#pragma subsystem windows: only for a program for Windows");
    if (make_dll && target != TARGET_WINDOWS && target != TARGET_X64 && target != TARGET_ARM64 &&
        target != TARGET_WINDOWS_ARM)
        fail(max1(dll_line), "#pragma dll: a DLL only for Windows (windows-x86, -x64, -arm, -arm64)");
    if (output_name[0] == 0) {
        set_output_name(windows());
        if (wasm()) str_copy(output_name + str_len(output_name), ".wasm");
    }
    first_pass();
    second_pass();
    write_output();
    if (out_length > 0) flush();        // the warnings
    return 0;
}
