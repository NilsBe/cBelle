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
int clock_time_get(int clock, int precision, char *time);
int args_sizes_get(char *count, char *size);
int args_get(char *argv, char *buf);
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
int console_version() {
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
void put_char(int c_c) {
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
int get_char() {
    if (con_get(0, con_byte, 1) != 1) return -1;
    return con_byte[0];
}

// the next byte from the keyboard without waiting: not on WebAssembly yet, -1
int poll_char() {
    return -1;
}

// a text up to its 0
void print(const char *c_s) {
    int c_n = 0;
    while (c_s[c_n] != 0) c_n++;
    con_end_pin_line();
    con_write(c_s, c_n);
}

// milliseconds of a clock that only goes forward (CLOCK_MONOTONIC: nanoseconds, 64 bits; 2^32 ns are 4294967 us)
int millis() {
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
int file_size(const char *c_name) {
    int c_fd = con_open(c_name, 0);
    if (c_fd < 0) return -1;
    int c_size = -1;
    if (fd_seek(c_fd, 0, 2, con_place) == 0) c_size = con_word(con_place);
    fd_close(c_fd);
    return c_size;
}

// c_count bytes of the file from c_offset on into c_buf: how many came, -1 if it is not there
int file_read(const char *c_name, char *c_buf, int c_offset, int c_count) {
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
int file_write(const char *c_name, const char *c_buf, int c_count) {
    int c_fd = con_open(c_name, 9);
    if (c_fd < 0) return -1;
    int c_put = con_put(c_fd, c_buf, c_count);
    fd_close(c_fd);
    return c_put;
}

// bytes of the flash: a PC has none, -1
int flash_read(unsigned c_address, char *c_buf, int c_count) {
    return -1;
}

// the text behind the name of the program on its command line ("" without one): WASI gives the arguments one behind
// the other, each with a 0 behind it; the first one is the name of the program, the others are put together with a
// blank between them
char con_args[4096];
char con_argv[1024];   // the addresses of the arguments (256 at most)
char con_sizes[8];
int con_args_at = -1;  // where the arguments begin in con_args; -1: not read yet
char *args() {
    if (con_args_at < 0) {
        con_args_at = 0;
        con_args[0] = 0;
        if (args_sizes_get(con_sizes, con_sizes + 4) != 0) return con_args;
        int c_count = con_word(con_sizes), c_n = con_word(con_sizes + 4);
        if (c_count > 256 || c_n > 4095) return con_args;
        if (args_get(con_argv, con_args) != 0) return con_args;
        con_args[c_n] = 0;
        int c_i = 0;
        while (c_i < c_n && con_args[c_i] != 0) c_i++;
        if (c_i < c_n) c_i++;
        con_args_at = c_i;
        for (int c_k = c_i; c_k < c_n - 1; c_k++) {
            if (con_args[c_k] == 0) con_args[c_k] = ' ';
        }
    }
    return con_args + con_args_at;
}

// println, print_int, put_hex, print_byte, print_mac, print_ip
#include "console_text.c"

// ---------- the pins: a PC has none ----------

// gpio_output and gpio_write (the names of the boards, blink.c): the state of the pin on the terminal, in one line
// that changes ("pin 2: on") until other output comes
void gpio_write(int c_pin, int c_on);
void gpio_output(int c_pin) {
    gpio_write(c_pin, 0);
}

void gpio_write(int c_pin, int c_on) {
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
