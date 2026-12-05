// The console functions on Windows, with the names of the consoles of the boards (lib\<board>\console.c): text to
// the console window and from the keyboard, milliseconds, the files (in the current folder), the arguments, and exit.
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
unsigned GetTickCount();
char *GetCommandLineA();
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
int console_version() {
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
void put_char(int c_c) {
    con_end_pin_line();
    con_byte[0] = c_c;
    con_write(con_byte, 1);
}

// the next byte from the keyboard (a line comes when Enter is pressed): waits for it; -1 at the end of the input
int get_char() {
    if (ReadFile(GetStdHandle(-10), con_byte, 1, con_count, 0) == 0 || con_count[0] == 0) return -1;
    return con_byte[0];
}

// the next byte from the keyboard without waiting: not on Windows yet, -1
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

// milliseconds since Windows started (timeGetTime to the millisecond: GetTickCount counts in steps of 16 ms)
int con_period = 0;
int millis() {
    if (con_period == 0) {
        timeBeginPeriod(1);
        con_period = 1;
    }
    return (int)timeGetTime();
}

// the size of a file in the current folder, -1 if it is not there
int file_size(const char *c_name) {
    unsigned c_h = CreateFileA(c_name, 0x80000000, 1, 0, 3, 0, 0);
    if (c_h == 0xFFFFFFFF) return -1;
    int c_size = (int)GetFileSize(c_h, 0);
    CloseHandle(c_h);
    return c_size;
}

// c_count bytes of the file from c_offset on into c_buf: how many came, -1 if it is not there
int file_read(const char *c_name, char *c_buf, int c_offset, int c_count) {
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
int file_write(const char *c_name, const char *c_buf, int c_count) {
    unsigned c_h = CreateFileA(c_name, 0x40000000, 0, 0, 2, 0x80, 0);
    if (c_h == 0xFFFFFFFF) return -1;
    int c_ok = WriteFile(c_h, c_buf, (unsigned)c_count, con_count, 0);
    CloseHandle(c_h);
    if (c_ok == 0) return -1;
    return 0;
}

// bytes of the flash: a PC has none, -1
int flash_read(unsigned c_address, char *c_buf, int c_count) {
    return -1;
}

// the text behind the name of the program on its command line ("" without one)
char *args() {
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
