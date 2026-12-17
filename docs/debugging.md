# Debugging: the map

`--map <file>` writes a plain-text map beside the output binary for a debugger. It records which source lines map to
which addresses, where each function starts and ends, where parameters and locals sit in the stack frame, and the
addresses and types of globals. The [Asmonite](https://github.com/NilsBe/asmonite) debugger reads this file to debug
cBelle binaries against C source on Windows, Linux under WSL and qemu, and microcontroller boards; the cBelle extension
for VS Code (`NilsBelde.cbelle`) reads it too.

## Format

The file contains one record per line, starting with a record keyword:

| Record | Meaning |
|---|---|
| `asmonite-map 1` | format identifier and version |
| `source cbelle.c` | primary source file name |
| `file 1 lib/console_core.c` | included file path and its numeric ID |
| `func name start end line` | function name, start address, end address, and name line number |
| `line address n` | address of first instruction on line `n` (preceded by `in 1` when line `n` is in file 1) |
| `param func name place type` | parameter and its frame offset (relative to `ebp`; r7 on Thumb, a15 on Xtensa, s0 on RISC-V) |
| `local func name place type [first last]` | local variable, using the same frame offset convention; one of an inner block also has the lines it lives in, from its declaration to the end of its block |
| `global name address type` | top-level variable |
| `const name value i32` | `enum` constant |
| `struct name bytes` | `struct` name and byte size |
| `field struct name offset type` | `struct` field name, byte offset, and type |
| `load address offset size` | board image segment: target load address, file offset, and byte size |

Type strings use `i32`, `u32`, `i64`, `u64`, `i16`, `u16`, `u8` (`char`), `i8` (`signed char`), `f32` (`float`, 4
bytes), `f64` (`double`, 8 bytes), `pchar` (`char *`), `s:name*` (pointer to `struct name`), `s:name` (`struct name`),
and arrays `i32[n]`, `u32[n]`, `i64[n]`, `u64[n]`, `i16[n]`, `u16[n]`, `i8[n]`, `f32[n]`, `f64[n]`, `char[n]`, and
`s:name[n]`. Any other pointer (`int *`, `float *`, `double *`) is `u32`. A debugger shows an `f32` or `f64` as the
shortest decimal that reads back to the same bits, in the form of C's `%g` (`0.1`, `1e+30`, `inf`, `-inf`, `nan`,
`-0`), and the bits in hex (`0.1 (0x3DCCCCCD)`). An array of more dimensions has all its sizes, as in C:
`int m[3][4]` is `i32[3][4]` (3 rows of `i32[4]`), `char names[3][8]` is `char[3][8]`. A bit field has its type, its
lowest bit and its bits in the `int` at its offset: `unsigned flags : 3` behind 5 bits is `u32:5:3`. A `struct` without
a name is called `{}` and its number (`s:{}7`).

A local of an inner block can hide a global or a local of an outer block with the same name. Its record then has
the lines it lives in (`local main x -12 i32 32 44`), and a debugger shows it only in those lines; of two in a line it
shows the one declared later, the inner one, as C sees it. A local of the outermost block of a function, and a
parameter, live in the whole function and have no lines.

On Windows x64 and ARM64, recorded addresses are offsets from the start of the EXE because Windows loads the image at a
varying base address. The debugger adds the load address at runtime.

## Example

```
asmonite-map 1
source cbelle.c
func sys_count 0x0040100c 0x00401077 160
line 0x0040100f 161
line 0x00401073 162
param sys_put_console buf 12 pchar
global GENERIC_READ 0x00420008 u32
struct file 12
field file name 0 i32
```
