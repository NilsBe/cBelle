// The console functions on Windows, with the names of the consoles of the boards (lib\<board>\console.c): text to
// the console window and from the keyboard, milliseconds, the files (in the current folder; by their names, and by a
// handle for FILE of stdio.c), the arguments, and exit.
// The flash a PC does not have; gpio_write shows the state of a pin as text. A program takes them with
// #include "console.c" (Asmonite passes -I cBelle\lib\windows -I cBelle\lib: wifi.c and tcp.c of a PC are there).
// The names of the parameters and locals here begin with c_: in cBelle a local may not have the name of a global of
// the program that includes this file.

// a C++ compiler takes these by their names of C
#ifdef __cplusplus
extern "C" {
#endif
#pragma import kernel32.dll
unsigned GetStdHandle(int n);
int WriteFile(unsigned h, const char *buf, unsigned n, char *written, unsigned ov);
int ReadFile(unsigned h, char *buf, unsigned n, char *got, unsigned ov);
unsigned CreateFileA(const char *name, unsigned access, unsigned share, unsigned sec, unsigned disp, unsigned flags,
                     unsigned tmpl);
int CloseHandle(unsigned h);
unsigned GetFileSize(unsigned h, unsigned high);
unsigned SetFilePointer(unsigned h, int dist, unsigned high, unsigned method);
int DeleteFileA(const char *name);
int MoveFileExA(const char *old_name, const char *new_name, unsigned flags);
unsigned GetCurrentProcess();
int DuplicateHandle(unsigned from_process, unsigned h, unsigned to_process, unsigned *new_h, unsigned access,
                    int inherit, unsigned options);
unsigned GetCurrentDirectoryA(unsigned n, char *buf);
void GetSystemTimeAsFileTime(unsigned *time);
unsigned GetTickCount();
char *GetCommandLineA();
unsigned GetEnvironmentVariableA(const char *name, char *buf, unsigned n);
void ExitProcess(unsigned code);

#pragma import winmm.dll
unsigned timeGetTime();
unsigned timeBeginPeriod(unsigned p);
#pragma import kernel32.dll
#ifdef __cplusplus
}
#endif

char con_byte[4];
char con_count[4];

// the program ends at once, from any depth, with this exit code
void exit(int c_code) {
    ExitProcess((unsigned)c_code);
}

// which functions there are: 2, as the consoles of the boards
int con_version() {
    return 2;
}

int con_pin_line = 0;  // the last output was the line of a pin (gpio_write): other output begins a new line

// c_n bytes at c_s to the console window, as they are
void con_write(const char *c_s, int c_n) {
    WriteFile(GetStdHandle(-11), c_s, (unsigned)c_n, con_count, 0);
}

// the line of a pin ended (before other output)
void con_end_pin_line() {
    if (con_pin_line) {
        con_pin_line = 0;
        con_write("\r\n", 2);
    }
}

// a byte to the console window
void con_put_char(int c_c) {
    con_end_pin_line();
    con_byte[0] = c_c;
    con_write(con_byte, 1);
}

// the next byte from the keyboard (a line comes when Enter is pressed): waits for it; -1 at the end of the input
int con_get_char() {
    if (ReadFile(GetStdHandle(-10), con_byte, 1, con_count, 0) == 0 || con_count[0] == 0) return -1;
    return con_byte[0];
}

// the next byte from the keyboard without waiting: not on Windows yet, -1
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

// milliseconds since Windows started (timeGetTime to the millisecond: GetTickCount counts in steps of 16 ms)
int con_period = 0;
int con_millis() {
    if (con_period == 0) {
        timeBeginPeriod(1);
        con_period = 1;
    }
    return (int)timeGetTime();
}

// the size of a file in the current folder, -1 if it is not there
int con_file_size(const char *c_name) {
    unsigned c_h = CreateFileA(c_name, 0x80000000, 1, 0, 3, 0, 0);
    if (c_h == 0xFFFFFFFF) return -1;
    int c_size = (int)GetFileSize(c_h, 0);
    CloseHandle(c_h);
    return c_size;
}

// c_count bytes of the file from c_offset on into c_buf: how many came, -1 if it is not there
int con_file_read(const char *c_name, char *c_buf, int c_offset, int c_count) {
    unsigned c_h = CreateFileA(c_name, 0x80000000, 1, 0, 3, 0, 0);
    if (c_h == 0xFFFFFFFF) return -1;
    SetFilePointer(c_h, c_offset, 0, 0);
    int c_got = 0;
    if (ReadFile(c_h, c_buf, (unsigned)c_count, con_count, 0) != 0)
        c_got = con_count[0] | (con_count[1] << 8) | (con_count[2] << 16) | (con_count[3] << 24);
    CloseHandle(c_h);
    return c_got;
}

// the file with the c_count bytes at c_buf (new, or in place of the one before): 0 done (as on the boards), -1 if
// it cannot be written
int con_file_write(const char *c_name, const char *c_buf, int c_count) {
    unsigned c_h = CreateFileA(c_name, 0x40000000, 0, 0, 2, 0x80, 0);
    if (c_h == 0xFFFFFFFF) return -1;
    int c_ok = WriteFile(c_h, c_buf, (unsigned)c_count, con_count, 0);
    CloseHandle(c_h);
    if (c_ok == 0) return -1;
    return 0;
}

// bytes of the flash: a PC has none, -1
int con_flash_read(unsigned c_address, char *c_buf, int c_count) {
    return -1;
}

// ---------- files by a handle (FILE of <stdio.h>: lib\stdio.c) ----------

// a PC has them; the consoles of the boards only the files by their names above
#define CON_FILES 1

// the handle of standard input (0), output (1) or error output (2)
int con_fd_std(int c_n) {
    return (int)GetStdHandle(-10 - c_n);
}

// the file c_name opened, c_how: 1 to read, 2 to write, 4 new (or emptied), 8 made if it is not there: its handle,
// -1 if it cannot be opened (the others may read and write it meanwhile, as C's library lets them)
int con_fd_open(const char *c_name, int c_how) {
    unsigned c_access = 0, c_disp = 3;
    if (c_how & 1) c_access = c_access | 0x80000000;
    if (c_how & 2) c_access = c_access | 0x40000000;
    if (c_how & 4)
        c_disp = 2;
    else if (c_how & 8)
        c_disp = 4;
    unsigned c_h = CreateFileA(c_name, c_access, 3, 0, c_disp, 0x80, 0);
    if (c_h == 0xFFFFFFFF) return -1;
    return (int)c_h;
}

// up to c_n bytes of the file c_h into c_buf: how many came (0 at its end), -1 on an error
int con_fd_read(int c_h, char *c_buf, int c_n) {
    if (ReadFile((unsigned)c_h, c_buf, (unsigned)c_n, con_count, 0) == 0) return -1;
    return con_count[0] | (con_count[1] << 8) | (con_count[2] << 16) | (con_count[3] << 24);
}

// the c_n bytes at c_buf into the file c_h: how many went, -1 on an error
int con_fd_write(int c_h, const char *c_buf, int c_n) {
    if (WriteFile((unsigned)c_h, c_buf, (unsigned)c_n, con_count, 0) == 0) return -1;
    return con_count[0] | (con_count[1] << 8) | (con_count[2] << 16) | (con_count[3] << 24);
}

// the place in the file c_h c_offset bytes from its start (c_whence 0), the place now (1) or its end (2): the new
// place, -1 on an error
int con_fd_seek(int c_h, int c_offset, int c_whence) {
    unsigned c_place = SetFilePointer((unsigned)c_h, c_offset, 0, (unsigned)c_whence);
    if (c_place == 0xFFFFFFFF) return -1;
    return (int)c_place;
}

// the file c_h closed: 0, -1 on an error
int con_fd_close(int c_h) {
    if (CloseHandle((unsigned)c_h) == 0) return -1;
    return 0;
}

// the file c_name deleted: 0, -1 if it cannot be
int con_file_remove(const char *c_name) {
    if (DeleteFileA(c_name) == 0) return -1;
    return 0;
}

// the file c_old under the name c_new (one there before is replaced, as on Linux): 0, -1 if it cannot be
int con_file_rename(const char *c_old, const char *c_new) {
    if (MoveFileExA(c_old, c_new, 1) == 0) return -1;
    return 0;
}

// a second handle of the file c_h (its own place in the file: Windows shares it, as dup on Linux), -1 if there is none
int con_fd_dup(int c_h) {
    unsigned c_new[2];  // a handle has 8 bytes on x64 and ARM64 (its high half 0)
    if (DuplicateHandle(GetCurrentProcess(), (unsigned)c_h, GetCurrentProcess(), c_new, 0, 0, 2) == 0) return -1;
    return (int)c_new[0];
}

// the current folder into c_buf (c_n bytes with the 0): 0, -1 if it does not fit
int con_file_cwd(char *c_buf, int c_n) {
    unsigned c_got = GetCurrentDirectoryA((unsigned)c_n, c_buf);
    if (c_got == 0 || c_got >= (unsigned)c_n) return -1;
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

// the seconds since 1970-01-01 00:00 UTC (the clock of Windows: 100 ns since 1601), the milliseconds into *c_ms
int con_wall(int *c_ms) {
    unsigned c_t[2], c_rest = 0;
    GetSystemTimeAsFileTime(c_t);
    // 11644473600 seconds from 1601 to 1970, in 100 ns: 0x019DB1DE D53E8000
    unsigned c_low = c_t[0] - 0xD53E8000U, c_high = c_t[1] - 0x019DB1DEU;
    if (c_t[0] < 0xD53E8000U) c_high--;
    int c_s = (int)con_divide64(c_high, c_low, 10000000U, &c_rest);
    *c_ms = (int)(c_rest / 10000U);
    return c_s;
}

// the text behind the name of the program on its command line ("" without one)
// getenv of <stdlib.h>: the value of the environment variable c_name (in a buffer of its own, up to 1023 bytes), NULL
// without one
#define CON_ENV 1
char *con_getenv(const char *c_name) {
    static char c_value[1024];
    unsigned c_n = GetEnvironmentVariableA(c_name, c_value, 1024);
    if (c_n == 0 || c_n >= 1024) return 0;
    return c_value;
}

char *con_args() {
    char *c_p = GetCommandLineA();
    if (c_p[0] == '"') {
        c_p = c_p + 1;
        while (c_p[0] != 0 && c_p[0] != '"') c_p = c_p + 1;
        if (c_p[0] == '"') c_p = c_p + 1;
    } else {
        while (c_p[0] != 0 && c_p[0] != ' ' && c_p[0] != '\t') c_p = c_p + 1;
    }
    while (c_p[0] == ' ' || c_p[0] == '\t') c_p = c_p + 1;
    return c_p;
}

// println, print_int, put_hex, print_byte, print_mac, print_ip
#include "console_text.c"

// ---------- the pins: a PC has none ----------

// gpio_output and gpio_write (the names of the boards, blink.c): the state of the pin in the console window, in one
// line that changes ("pin 2: on") until other output comes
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
