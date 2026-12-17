// The console functions on Linux, with the names of the consoles of the boards (lib\<board>\console.c) and of Windows
// (lib\console.c): text to the terminal and from the keyboard, milliseconds, the files (in the current folder; by their
// names, and by a handle for FILE of stdio.c), the arguments, and exit; all through the libc (libc.so.6, where cbelle
// --target linux-x86 takes every function without a body from). A PC has no flash; gpio_write shows the state of a pin
// as text. A program takes them with #include "console.c" and -I cBelle\lib\linux -I cBelle\lib.
// macOS (--target macos-x64, macos-arm64) takes this file too, through lib\macos\console.c: the libSystem has the same functions;
// different are the number of the clock, the flags of open and where the arguments are (#ifdef __APPLE__).
// The names of the parameters and locals here begin with c_: in cBelle a local may not have the name of a global of
// the program that includes this file.

// a C++ compiler takes these by their names of C
#ifdef __cplusplus
extern "C" {
#endif
int write(int fd, const char *buf, unsigned n);
int read(int fd, char *buf, unsigned n);
int open(const char *name, int flags, int mode);
int close(int fd);
int lseek(int fd, int offset, int whence);
int clock_gettime(int clock, char *ts);
int fflush(void *stream);
int unlink(const char *name);
int renameat(int old_dir, const char *old_name, int new_dir, const char *new_name);
int dup(int fd);
char *getcwd(char *buf, unsigned n);
void _exit(int code);
#ifdef __APPLE__
int getpid();
int sysctl(int *name, unsigned count, char *old, char *old_size, char *new_value, int new_size);
#endif
#ifdef __cplusplus
}
#endif

// CLOCK_MONOTONIC and O_WRONLY | O_CREAT | O_TRUNC: other numbers on macOS
#ifdef __APPLE__
#define CON_CLOCK 6
#define CON_WRITE_NEW 0x601
#else
#define CON_CLOCK 1
#define CON_WRITE_NEW 0x241
#endif
// O_CREAT, O_TRUNC and AT_FDCWD (the current folder for renameat): other numbers on macOS
#ifdef __APPLE__
#define CON_CREATE 0x200
#define CON_EMPTY 0x400
#define CON_HERE (-2)
#else
#define CON_CREATE 0x40
#define CON_EMPTY 0x200
#define CON_HERE (-100)
#endif

char con_byte[4];
// a struct timespec: the seconds, the nanoseconds (on 64 bits, x64 and ARM64, each one 8 bytes)
#ifdef __x86_64__
#define CON_TIME_64
#endif
#ifdef __aarch64__
#define CON_TIME_64
#endif
#ifdef CON_TIME_64
char con_time[16];
#else
char con_time[8];
#endif

// the program ends at once, from any depth, with this exit code (what printf of the libc still holds is written
// first: the name exit is this function, so the libc's own exit is not reachable here)
void exit(int c_code) {
    fflush((char *)0);
    _exit(c_code);
}

// which functions there are: 2, as the consoles of the boards
int con_version() {
    return 2;
}

int con_pin_line = 0;  // the last output was the line of a pin (gpio_write): other output begins a new line

// c_n bytes at c_s to the terminal, as they are; the line end "\r\n" of println as Linux writes it: "\n"
void con_write(const char *c_s, int c_n) {
    if (c_n == 2 && c_s[0] == '\r' && c_s[1] == '\n') {
        c_s = c_s + 1;
        c_n = 1;
    }
    write(1, c_s, (unsigned)c_n);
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

// the next byte from the keyboard (a line comes when Enter is pressed): waits for it; -1 at the end of the input
int con_get_char() {
    if (read(0, con_byte, 1) != 1) return -1;
    return con_byte[0];
}

// the next byte from the keyboard without waiting: not on Linux yet, -1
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

// the 4 bytes at c_p as a number, the lowest first
int con_word(char *c_p) {
    return c_p[0] | (c_p[1] << 8) | (c_p[2] << 16) | (c_p[3] << 24);
}

// milliseconds of a clock that only goes forward (CLOCK_MONOTONIC: since the system started)
int con_millis() {
    clock_gettime(CON_CLOCK, con_time);
#ifdef CON_TIME_64
    return con_word(con_time) * 1000 + con_word(con_time + 8) / 1000000;
#else
    return con_word(con_time) * 1000 + con_word(con_time + 4) / 1000000;
#endif
}

// the size of a file in the current folder, -1 if it is not there
int con_file_size(const char *c_name) {
    int c_fd = open(c_name, 0, 0);
    if (c_fd < 0) return -1;
    int c_size = lseek(c_fd, 0, 2);
    close(c_fd);
    return c_size;
}

// c_count bytes of the file from c_offset on into c_buf: how many came, -1 if it is not there
int con_file_read(const char *c_name, char *c_buf, int c_offset, int c_count) {
    int c_fd = open(c_name, 0, 0);
    if (c_fd < 0) return -1;
    lseek(c_fd, c_offset, 0);
    int c_got = read(c_fd, c_buf, (unsigned)c_count);
    close(c_fd);
    if (c_got < 0) return 0;
    return c_got;
}

// the file with the c_count bytes at c_buf (new, or in place of the one before; O_WRONLY | O_CREAT | O_TRUNC,
// rw-r--r--): 0 done (as on the boards), -1 if it cannot be written
int con_file_write(const char *c_name, const char *c_buf, int c_count) {
    int c_fd = open(c_name, CON_WRITE_NEW, 420);
    if (c_fd < 0) return -1;
    int c_put = write(c_fd, c_buf, (unsigned)c_count);
    close(c_fd);
    if (c_put != c_count) return -1;
    return 0;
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

// the file c_name opened, c_how: 1 to read, 2 to write, 4 new (or emptied), 8 made if it is not there (rw-rw-rw-
// less the umask, as fopen makes it): its fd, -1 if it cannot be opened
int con_fd_open(const char *c_name, int c_how) {
    int c_flags = 0;
    if ((c_how & 3) == 3)
        c_flags = 2;
    else if (c_how & 2)
        c_flags = 1;
    if (c_how & 12) c_flags = c_flags | CON_CREATE;
    if (c_how & 4) c_flags = c_flags | CON_EMPTY;
    return open(c_name, c_flags, 438);
}

// up to c_n bytes of the file c_h into c_buf: how many came (0 at its end), -1 on an error
int con_fd_read(int c_h, char *c_buf, int c_n) {
    return read(c_h, c_buf, (unsigned)c_n);
}

// the c_n bytes at c_buf into the file c_h: how many went, -1 on an error
int con_fd_write(int c_h, const char *c_buf, int c_n) {
    return write(c_h, c_buf, (unsigned)c_n);
}

// the place in the file c_h c_offset bytes from its start (c_whence 0), the place now (1) or its end (2): the new
// place, -1 on an error
int con_fd_seek(int c_h, int c_offset, int c_whence) {
    return lseek(c_h, c_offset, c_whence);
}

// the file c_h closed: 0, -1 on an error
int con_fd_close(int c_h) {
    return close(c_h);
}

// the file c_name deleted: 0, -1 if it cannot be
int con_file_remove(const char *c_name) {
    return unlink(c_name);
}

// the file c_old under the name c_new (one there before is replaced): 0, -1 if it cannot be
int con_file_rename(const char *c_old, const char *c_new) {
    return renameat(CON_HERE, c_old, CON_HERE, c_new);
}

// a second handle of the file c_h (dup): its fd, -1 if there is none
int con_fd_dup(int c_h) {
    return dup(c_h);
}

// the current folder into c_buf (c_n bytes with the 0): 0, -1 if it does not fit
int con_file_cwd(char *c_buf, int c_n) {
    if (getcwd(c_buf, (unsigned)c_n) == 0) return -1;
    return 0;
}

// ---------- the time of day ----------

// a PC has it (time of <time.h>: lib\time.c); the boards have no clock of the day
#define CON_WALL 1

// the seconds since 1970-01-01 00:00 UTC (CLOCK_REALTIME), the milliseconds into *c_ms
int con_wall(int *c_ms) {
    clock_gettime(0, con_time);
#ifdef CON_TIME_64
    *c_ms = con_word(con_time + 8) / 1000000;
#else
    *c_ms = con_word(con_time + 4) / 1000000;
#endif
    return con_word(con_time);
}

// the text behind the name of the program on its command line ("" without one): Linux keeps the arguments in
// /proc/self/cmdline, each with a 0 behind it; the first one is the name of the program, the others are put together
// with a blank between them
char con_arg_line[4096];
int con_args_at = -1;  // where the arguments begin in con_args; -1: not read yet
#ifdef __APPLE__
// macOS: sysctl KERN_PROCARGS2 gives the number of the arguments, the path of the program, zeros, then the arguments
// (each with a 0 behind it, the environment behind them) into a buffer of the program (argv of main lies above 4 GB):
// the arguments into con_args as /proc/self/cmdline has them; their length
char con_procargs[8192];
int con_mib[3];
char con_size[8];      // a size_t
int con_mac_args() {
    con_mib[0] = 1;     // CTL_KERN
    con_mib[1] = 49;    // KERN_PROCARGS2
    con_mib[2] = getpid();
    con_size[0] = 0;
    con_size[1] = 0x20; // 8192
    if (sysctl(con_mib, 3, con_procargs, con_size, (char *)0, 0) != 0) return 0;
    int c_total = con_word(con_size), c_count = con_word(con_procargs), c_i = 4, c_n = 0, c_seen = 0;
    while (c_i < c_total && con_procargs[c_i] != 0) c_i++;
    while (c_i < c_total && con_procargs[c_i] == 0) c_i++;
    while (c_i < c_total && c_seen < c_count && c_n < 4095) {
        con_arg_line[c_n] = con_procargs[c_i];
        if (con_procargs[c_i] == 0) c_seen++;
        c_n++;
        c_i++;
    }
    return c_n;
}
#endif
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

// getenv of <stdlib.h>: the value of the environment variable c_name, NULL without one. Linux has the environment in
// /proc/self/environ ("NAME=value", each with a 0 behind it), macOS behind the arguments of KERN_PROCARGS2 (up to
// 16 KB of them).
#define CON_ENV 1
char *con_getenv(const char *c_name) {
    static char c_env[16384];
#ifdef __APPLE__
    static int c_mib[3];
    static char c_size[8];      // a size_t (in the data: the stack of macOS lies above 4 GB)
    c_mib[0] = 1;       // CTL_KERN
    c_mib[1] = 49;      // KERN_PROCARGS2
    c_mib[2] = getpid();
    for (int c_k = 0; c_k < 8; c_k++) c_size[c_k] = 0;
    c_size[1] = 0x40;   // 16384
    if (sysctl(c_mib, 3, c_env, c_size, (char *)0, 0) != 0) return 0;
    int c_total = con_word(c_size), c_count = con_word(c_env), c_i = 4, c_seen = 0;
    if (c_total > 16383) c_total = 16383;
    // the path of the program, the zeros behind it, the arguments: the environment begins behind them
    while (c_i < c_total && c_env[c_i] != 0) c_i++;
    while (c_i < c_total && c_env[c_i] == 0) c_i++;
    while (c_i < c_total && c_seen < c_count) {
        if (c_env[c_i] == 0) c_seen++;
        c_i++;
    }
    c_env[c_total] = 0;
    return con_env_find(c_env + c_i, c_total - c_i, c_name);
#else
    int c_n = con_file_read("/proc/self/environ", c_env, 0, 16383);
    if (c_n < 0) return 0;
    c_env[c_n] = 0;
    return con_env_find(c_env, c_n, c_name);
#endif
}

char *con_args() {
    if (con_args_at < 0) {
#ifdef __APPLE__
        int c_n = con_mac_args();
#else
        int c_n = con_file_read("/proc/self/cmdline", con_arg_line, 0, 4095);
#endif
        if (c_n < 0) c_n = 0;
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
