// The console functions on WebAssembly (--target wasm32-wasi), with the names of the consoles of the boards
// (lib\<board>\console.c) and of Windows (lib\console.c): text to the terminal and from the keyboard, milliseconds,
// the files (in the folder WASI gives the program first: fd 3, the current folder of tests\wasm_run.mjs), the
// arguments, and exit; all through WASI (wasi_snapshot_preview1, where cbelle takes every function without a body
// from). A PC has no flash; gpio_write shows the state of a pin as text. A program takes them with
// #include "console.c" and -I cBelle\lib\wasi -I cBelle\lib; node cBelle\tests\wasm_run.mjs <program>.wasm runs it.
// The names of the parameters and locals here begin with c_: in cBelle a local may not have the name of a global of
// the program that includes this file.

// an iovec of WASI: the address of the bytes, their number
struct con_iovec {
    char *base;
    int length;
};

// a C++ compiler takes these by their names of C
#ifdef __cplusplus
extern "C" {
#endif
// the functions of WASI: each gives 0 or the number of an error (errno); cbelle passes the parameters of 64 bits of
// path_open, fd_seek and clock_time_get as an int widened with its sign
int fd_write(int fd, struct con_iovec *iovs, int count, char *written);
int fd_read(int fd, struct con_iovec *iovs, int count, char *got);
int fd_close(int fd);
int fd_seek(int fd, int offset, int whence, char *position);
int path_open(int fd, int dirflags, const char *path, int path_length, int oflags, int rights, int inheriting,
              int fdflags, char *opened);
int path_unlink_file(int fd, const char *path, int path_length);
int path_rename(int fd, const char *old_path, int old_length, int new_fd, const char *new_path, int new_length);
int clock_time_get(int clock, int precision, char *time);
int args_sizes_get(char *count, char *size);
int args_get(char *argv, char *buf);
int environ_sizes_get(char *count, char *size);
int environ_get(char *environ, char *buf);
void proc_exit(int code);
#ifdef __cplusplus
}
#endif

char con_byte[4];
char con_count[4];
char con_place[8];      // a position in a file, a time: 64 bits
struct con_iovec con_iov;

// the program ends at once, from any depth, with this exit code
void exit(int c_code) {
    proc_exit(c_code);
}

// which functions there are: 2, as the consoles of the boards
int con_version() {
    return 2;
}

int con_pin_line = 0;  // the last output was the line of a pin (gpio_write): other output begins a new line

// the 4 bytes at c_p as a number, the lowest first
int con_word(char *c_p) {
    return c_p[0] | (c_p[1] << 8) | (c_p[2] << 16) | (c_p[3] << 24);
}

// c_n bytes at c_s into the file c_fd, all of them: 0, -1 if they cannot be written
int con_put(int c_fd, const char *c_s, int c_n) {
    while (c_n > 0) {
        con_iov.base = (char *)c_s;
        con_iov.length = c_n;
        if (fd_write(c_fd, &con_iov, 1, con_count) != 0) return -1;
        int c_done = con_word(con_count);
        if (c_done <= 0) return -1;
        c_s = c_s + c_done;
        c_n = c_n - c_done;
    }
    return 0;
}

// c_n bytes at c_s to the terminal, as they are; the line end "\r\n" of println as Linux writes it: "\n"
void con_write(const char *c_s, int c_n) {
    if (c_n == 2 && c_s[0] == '\r' && c_s[1] == '\n') {
        c_s = c_s + 1;
        c_n = 1;
    }
    con_put(1, c_s, c_n);
}

// the line of a pin ended (before other output)
void con_end_pin_line() {
    if (con_pin_line) {
        con_pin_line = 0;
        con_write("\r\n", 2);
    }
}

// a byte to the terminal
void con_put_char(int c_c) {
    con_end_pin_line();
    con_byte[0] = c_c;
    con_write(con_byte, 1);
}

// up to c_n bytes of the file c_fd into c_buf: how many came (0 at its end), -1 if it cannot be read
int con_get(int c_fd, char *c_buf, int c_n) {
    con_iov.base = c_buf;
    con_iov.length = c_n;
    if (fd_read(c_fd, &con_iov, 1, con_count) != 0) return -1;
    return con_word(con_count);
}

// the next byte from the keyboard (a line comes when Enter is pressed): waits for it; -1 at the end of the input
int con_get_char() {
    if (con_get(0, con_byte, 1) != 1) return -1;
    return con_byte[0];
}

// the next byte from the keyboard without waiting: not on WebAssembly yet, -1
int con_poll_char() {
    return -1;
}

// a text up to its 0
void con_print(const char *c_s) {
    int c_n = 0;
    while (c_s[c_n] != 0) c_n++;
    con_end_pin_line();
    con_write(c_s, c_n);
}

// milliseconds of a clock that only goes forward (CLOCK_MONOTONIC: nanoseconds, 64 bits; 2^32 ns are 4294967 us)
int con_millis() {
    clock_time_get(1, 1000, con_place);
    unsigned c_low = (unsigned)con_word(con_place), c_high = (unsigned)con_word(con_place + 4);
    return (int)((c_low / 1000 + c_high * 4294967U) / 1000);
}

// the file c_name in the folder of the program: its fd, -1 if it cannot be opened (c_oflags: 1 create, 8 truncate;
// the rights fd_read, fd_seek, fd_tell, fd_write, fd_filestat_get and fd_filestat_set_size: no more than the folder
// gives on, else WASI refuses with ENOTCAPABLE)
int con_open(const char *c_name, int c_oflags) {
    int c_n = 0;
    while (c_name[c_n] != 0) c_n++;
    if (c_n >= 2 && c_name[0] == '.' && c_name[1] == '/') {
        c_name = c_name + 2;
        c_n = c_n - 2;
    }
    if (path_open(3, 1, c_name, c_n, c_oflags, 0x6000066, 0, 0, con_count) != 0) return -1;
    return con_word(con_count);
}

// the size of a file in the folder of the program, -1 if it is not there
int con_file_size(const char *c_name) {
    int c_fd = con_open(c_name, 0);
    if (c_fd < 0) return -1;
    int c_size = -1;
    if (fd_seek(c_fd, 0, 2, con_place) == 0) c_size = con_word(con_place);
    fd_close(c_fd);
    return c_size;
}

// c_count bytes of the file from c_offset on into c_buf: how many came, -1 if it is not there
int con_file_read(const char *c_name, char *c_buf, int c_offset, int c_count) {
    int c_fd = con_open(c_name, 0);
    if (c_fd < 0) return -1;
    fd_seek(c_fd, c_offset, 0, con_place);
    int c_got = 0;
    while (c_got < c_count) {
        int c_n = con_get(c_fd, c_buf + c_got, c_count - c_got);
        if (c_n <= 0) break;
        c_got = c_got + c_n;
    }
    fd_close(c_fd);
    return c_got;
}

// the file with the c_count bytes at c_buf (new, or in place of the one before): 0 done (as on the boards), -1 if it
// cannot be written
int con_file_write(const char *c_name, const char *c_buf, int c_count) {
    int c_fd = con_open(c_name, 9);
    if (c_fd < 0) return -1;
    int c_put = con_put(c_fd, c_buf, c_count);
    fd_close(c_fd);
    return c_put;
}

// bytes of the flash: a PC has none, -1
int con_flash_read(unsigned c_address, char *c_buf, int c_count) {
    return -1;
}

// ---------- files by a handle (FILE of <stdio.h>: lib\stdio.c) ----------

// a PC has them; the consoles of the boards only the files by their names above
#define CON_FILES 1

// the handle of standard input (0), output (1) or error output (2): its fd
int con_fd_std(int c_n) {
    return c_n;
}

// the file c_name opened in the folder of the program, c_how: 1 to read, 2 to write, 4 new (or emptied), 8 made if
// it is not there: its fd, -1 if it cannot be opened
int con_fd_open(const char *c_name, int c_how) {
    int c_oflags = 0;
    if (c_how & 12) c_oflags = 1;
    if (c_how & 4) c_oflags = c_oflags | 8;
    return con_open(c_name, c_oflags);
}

// up to c_n bytes of the file c_h into c_buf: how many came (0 at its end), -1 on an error
int con_fd_read(int c_h, char *c_buf, int c_n) {
    return con_get(c_h, c_buf, c_n);
}

// the c_n bytes at c_buf into the file c_h: how many went, -1 on an error
int con_fd_write(int c_h, const char *c_buf, int c_n) {
    if (con_put(c_h, c_buf, c_n) != 0) return -1;
    return c_n;
}

// the place in the file c_h c_offset bytes from its start (c_whence 0), the place now (1) or its end (2): the new
// place, -1 on an error
int con_fd_seek(int c_h, int c_offset, int c_whence) {
    if (fd_seek(c_h, c_offset, c_whence, con_place) != 0) return -1;
    return con_word(con_place);
}

// the file c_h closed: 0, -1 on an error
int con_fd_close(int c_h) {
    if (fd_close(c_h) != 0) return -1;
    return 0;
}

// the length of the name c_name without a "./" in front, which con_bare leaves out
int con_bare_length(const char *c_name) {
    int c_n = 0;
    while (c_name[c_n] != 0) c_n++;
    if (c_n >= 2 && c_name[0] == '.' && c_name[1] == '/') return c_n - 2;
    return c_n;
}

const char *con_bare(const char *c_name) {
    if (c_name[0] == '.' && c_name[1] == '/') return c_name + 2;
    return c_name;
}

// the file c_name deleted: 0, -1 if it cannot be
int con_file_remove(const char *c_name) {
    if (path_unlink_file(3, con_bare(c_name), con_bare_length(c_name)) != 0) return -1;
    return 0;
}

// the file c_old under the name c_new (one there before is replaced): 0, -1 if it cannot be
int con_file_rename(const char *c_old, const char *c_new) {
    if (path_rename(3, con_bare(c_old), con_bare_length(c_old), 3, con_bare(c_new), con_bare_length(c_new)) != 0)
        return -1;
    return 0;
}

// a second handle of the file c_h: WASI has none (fd_renumber moves one), -1
int con_fd_dup(int c_h) {
    return -1;
}

// the current folder: the folder WASI gives the program, "."; 0, -1 if it does not fit
int con_file_cwd(char *c_buf, int c_n) {
    if (c_n < 2) return -1;
    c_buf[0] = '.';
    c_buf[1] = 0;
    return 0;
}

// ---------- the time of day ----------

// a PC has it (time of <time.h>: lib\time.c); the boards have no clock of the day
#define CON_WALL 1

// the number of 64 bits c_high, c_low divided by c_d (from 2 to 2^31): its low 32 bits, the rest into *c_rest
unsigned con_divide64(unsigned c_high, unsigned c_low, unsigned c_d, unsigned *c_rest) {
    unsigned c_r = 0, c_q = 0;
    for (int c_i = 63; c_i >= 0; c_i--) {
        unsigned c_bit = 0;
        if (c_i >= 32)
            c_bit = (c_high >> (c_i - 32)) & 1;
        else
            c_bit = (c_low >> c_i) & 1;
        c_r = (c_r << 1) | c_bit;
        c_q = c_q << 1;
        if (c_r >= c_d) {
            c_r = c_r - c_d;
            c_q = c_q | 1;
        }
    }
    *c_rest = c_r;
    return c_q;
}

// the seconds since 1970-01-01 00:00 UTC (the clock 0 of WASI, in nanoseconds), the milliseconds into *c_ms
int con_wall(int *c_ms) {
    unsigned c_rest = 0;
    clock_time_get(0, 1000, con_place);
    unsigned c_low = (unsigned)con_word(con_place), c_high = (unsigned)con_word(con_place + 4);
    int c_s = (int)con_divide64(c_high, c_low, 1000000000U, &c_rest);
    *c_ms = (int)(c_rest / 1000000U);
    return c_s;
}

// the text behind the name of the program on its command line ("" without one): WASI gives the arguments one behind
// the other, each with a 0 behind it; the first one is the name of the program, the others are put together with a
// blank between them
char con_arg_line[4096];
char con_argv[1024];   // the addresses of the arguments (256 at most)
char con_sizes[8];
int con_args_at = -1;  // where the arguments begin in con_args; -1: not read yet
// the value of c_name in the c_n bytes of variables at c_env ("NAME=value", each with a 0 behind it), NULL without it
char *con_env_find(char *c_env, int c_n, const char *c_name) {
    int c_i = 0;
    while (c_i < c_n && c_env[c_i] != 0) {
        int c_k = 0;
        while (c_name[c_k] != 0 && c_env[c_i + c_k] == c_name[c_k]) c_k++;
        if (c_name[c_k] == 0 && c_env[c_i + c_k] == '=') return c_env + c_i + c_k + 1;
        while (c_i < c_n && c_env[c_i] != 0) c_i++;
        c_i++;
    }
    return 0;
}

// getenv of <stdlib.h>: the value of the environment variable c_name (environ_get: "NAME=value", each with a 0 behind
// it; up to 8 KB of them), NULL without one
#define CON_ENV 1
char *con_getenv(const char *c_name) {
    static char c_env[8192];
    static char c_ptrs[2048];   // the addresses of the variables (512 at most)
    static char c_sizes[8];
    if (environ_sizes_get(c_sizes, c_sizes + 4) != 0) return 0;
    int c_count = con_word(c_sizes), c_n = con_word(c_sizes + 4);
    if (c_count > 512 || c_n > 8191) return 0;
    if (environ_get(c_ptrs, c_env) != 0) return 0;
    c_env[c_n] = 0;
    return con_env_find(c_env, c_n, c_name);
}

char *con_args() {
    if (con_args_at < 0) {
        con_args_at = 0;
        con_arg_line[0] = 0;
        if (args_sizes_get(con_sizes, con_sizes + 4) != 0) return con_arg_line;
        int c_count = con_word(con_sizes), c_n = con_word(con_sizes + 4);
        if (c_count > 256 || c_n > 4095) return con_arg_line;
        if (args_get(con_argv, con_arg_line) != 0) return con_arg_line;
        con_arg_line[c_n] = 0;
        int c_i = 0;
        while (c_i < c_n && con_arg_line[c_i] != 0) c_i++;
        if (c_i < c_n) c_i++;
        con_args_at = c_i;
        for (int c_k = c_i; c_k < c_n - 1; c_k++) {
            if (con_arg_line[c_k] == 0) con_arg_line[c_k] = ' ';
        }
    }
    return con_arg_line + con_args_at;
}

// println, print_int, put_hex, print_byte, print_mac, print_ip
#include "console_text.c"

// ---------- the pins: a PC has none ----------

// gpio_output and gpio_write (the names of the boards, blink.c): the state of the pin on the terminal, in one line
// that changes ("pin 2: on") until other output comes
void con_gpio_write(int c_pin, int c_on);
void con_gpio_output(int c_pin) {
    con_gpio_write(c_pin, 0);
}

void con_gpio_write(int c_pin, int c_on) {
    con_write("\rpin ", 5);
    if (c_pin >= 10) {
        con_byte[0] = '0' + c_pin / 10 % 10;
        con_write(con_byte, 1);
    }
    con_byte[0] = '0' + c_pin % 10;
    con_write(con_byte, 1);
    if (c_on)
        con_write(": on ", 5);
    else
        con_write(": off", 5);
    con_pin_line = 1;
}
