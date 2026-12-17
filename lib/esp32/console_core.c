// The functions of the console for a program that it starts (run in the console, Run in the window ESP32 Board
// Files), for include "console.c": text to the terminal and from it, milliseconds, the files of the console,
// the flash, and exit. They lie at fixed places in the console (from 0x4009C800, each 4 bytes after the one before;
// boards/esp32/console.asm, jt_exit) and are called as the functions of the ROM.
// Only with the console: a program that the board starts from the flash by itself has none yet.
// The names of the parameters and local variables here begin with c_: in cBelle a local may not have the name of a
// global of the program that includes this file (an assignment would change that global).

// the program ends at once, from any depth: the console says "Program ended (code n)"
#pragma at 0x4009C800
void exit(int c_code);
// which functions the console has: 2 (the ones here; 1: without args)
#pragma at 0x4009C804
int con_version();
// a byte to the terminal
#pragma at 0x4009C808
void con_put_char(int c_c);
// the next byte from the terminal: waits for it
#pragma at 0x4009C80C
int con_get_char();
// the next byte from the terminal, -1 if none came
#pragma at 0x4009C810
int con_poll_char();
// a text up to its 0
#pragma at 0x4009C814
void con_print(const char *c_s);
// milliseconds; call it at least once in 100 seconds (it counts the cycles of the core)
#pragma at 0x4009C818
int con_millis();
// the length of a file of the console, -1 if there is none
#pragma at 0x4009C81C
int con_file_size(const char *c_name);
// up to c_count bytes of the file from c_offset on into c_buf: how many (0 from its end on), -1 no such file
#pragma at 0x4009C820
int con_file_read(const char *c_name, char *c_buf, int c_offset, int c_count);
// a file with c_count bytes from c_buf (a new one, or a new text for one): 0 done, -1 the directory is full (64
// files), -2 no room in the flash, -3 the flash cannot be written, -4 not a valid name (1 to 19 characters, no
// spaces), -5 no file system (format in the console)
#pragma at 0x4009C824
int con_file_write(const char *c_name, const char *c_buf, int c_count);
// c_count bytes of the flash from c_address on into c_buf: 0 done, -1 the flash cannot be read there
#pragma at 0x4009C828
int con_flash_read(unsigned c_address, char *c_buf, int c_count);
// the arguments of the program: the rest of the line when the console started it as a command ("runs 5" in the
// console starts runs.bin with "5"), "" for run
#pragma at 0x4009C82C
char *con_args();

// println, print_int, put_hex, print_byte, print_mac, print_ip (lib\console_text.c)
#include "console_text.c"

// ---------- the pins: gpio_output, gpio_write (the same names on every board) ----------
// A pin as an output and its level; the registers differ from chip to chip, these functions not.

unsigned *con_gpio = (unsigned *)0x3FF44000;  // the GPIO registers (FUNCn_OUT_SEL from 0x530)
unsigned *con_iomux = (unsigned *)0x3FF49000;  // IO_MUX: the function of each pin

// the register of the pin in IO_MUX (bytes; not in the order of the pins), 0 for a pin that is not there
int con_mux_off(int c_pin) {
    if (c_pin == 0)
        return 0x44;
    if (c_pin == 1)
        return 0x88;
    if (c_pin == 2)
        return 0x40;
    if (c_pin == 3)
        return 0x84;
    if (c_pin == 4)
        return 0x48;
    if (c_pin == 5)
        return 0x6C;
    if (c_pin == 6)
        return 0x60;
    if (c_pin == 7)
        return 0x64;
    if (c_pin == 8)
        return 0x68;
    if (c_pin == 9)
        return 0x54;
    if (c_pin == 10)
        return 0x58;
    if (c_pin == 11)
        return 0x5C;
    if (c_pin == 12)
        return 0x34;
    if (c_pin == 13)
        return 0x38;
    if (c_pin == 14)
        return 0x30;
    if (c_pin == 15)
        return 0x3C;
    if (c_pin == 16)
        return 0x4C;
    if (c_pin == 17)
        return 0x50;
    if (c_pin == 18)
        return 0x70;
    if (c_pin == 19)
        return 0x74;
    if (c_pin == 21)
        return 0x7C;
    if (c_pin == 22)
        return 0x80;
    if (c_pin == 23)
        return 0x8C;
    if (c_pin == 25)
        return 0x24;
    if (c_pin == 26)
        return 0x28;
    if (c_pin == 27)
        return 0x2C;
    if (c_pin == 32)
        return 0x1C;
    if (c_pin == 33)
        return 0x20;
    return 0;
}

// the pin an output (the function GPIO, a simple output of the GPIO matrix), low first; 34 .. 39 are inputs only
void con_gpio_write(int c_pin, int c_on);
void con_gpio_output(int c_pin) {
    int c_off = con_mux_off(c_pin);
    if (c_off == 0)
        return;
    con_iomux[c_off / 4] = 0x2800;  // MCU_SEL 2: GPIO, FUN_DRV 2
    con_gpio[0x530 / 4 + c_pin] = 0x100;  // FUNCn_OUT_SEL: the level of GPIO_OUT
    con_gpio_write(c_pin, 0);
    if (c_pin < 32)
        con_gpio[0x24 / 4] = (unsigned)(1 << c_pin);  // GPIO_ENABLE_W1TS
    else
        con_gpio[0x30 / 4] = (unsigned)(1 << (c_pin - 32));  // GPIO_ENABLE1_W1TS
}

// the pin high (c_on not 0) or low
void con_gpio_write(int c_pin, int c_on) {
    if (c_pin < 0 || c_pin > 39)
        return;
    if (c_pin < 32) {
        if (c_on)
            con_gpio[0x08 / 4] = (unsigned)(1 << c_pin);  // GPIO_OUT_W1TS
        else
            con_gpio[0x0C / 4] = (unsigned)(1 << c_pin);  // GPIO_OUT_W1TC
    } else {
        if (c_on)
            con_gpio[0x14 / 4] = (unsigned)(1 << (c_pin - 32));  // GPIO_OUT1_W1TS
        else
            con_gpio[0x18 / 4] = (unsigned)(1 << (c_pin - 32));  // GPIO_OUT1_W1TC
    }
}
