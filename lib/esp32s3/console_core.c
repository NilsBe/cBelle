// The functions of the console of the ESP32-S3 for a program that it starts (run in the console, F9 of Asmonite),
// for include "console.c": text to the terminal and from it, milliseconds, the files of the console, the flash, and
// exit. They lie at fixed places in the console (from 0x403C0800, each 4 bytes after the one before;
// boards/esp32s3/console.asm, jt_exit) and are called as the functions of the ROM. The same functions as on the ESP32
// (lib\esp32\console.c), at the addresses of the S3.
// Only with the console: a program that the board starts from the flash by itself has none yet.
// The names of the parameters and local variables here begin with c_: in cBelle a local may not have the name of a
// global of the program that includes this file (an assignment would change that global).

// the program ends at once, from any depth: the console says "Program ended (code n)"
#pragma at 0x403C0800
void exit(int c_code);
// the version of the console (boards/common/console_version.asm: the same number on all boards)
#pragma at 0x403C0804
int con_version();
// a byte to the terminal
#pragma at 0x403C0808
void con_put_char(int c_c);
// the next byte from the terminal: waits for it
#pragma at 0x403C080C
int con_get_char();
// the next byte from the terminal, -1 if none came
#pragma at 0x403C0810
int con_poll_char();
// a text up to its 0
#pragma at 0x403C0814
void con_print(const char *c_s);
// milliseconds; call it at least once in 100 seconds (it counts the cycles of the core)
#pragma at 0x403C0818
int con_millis();
// the length of a file of the console, -1 if there is none
#pragma at 0x403C081C
int con_file_size(const char *c_name);
// up to c_count bytes of the file from c_offset on into c_buf: how many (0 from its end on), -1 no such file
#pragma at 0x403C0820
int con_file_read(const char *c_name, char *c_buf, int c_offset, int c_count);
// a file with c_count bytes from c_buf (a new one, or a new text for one): 0 done, -1 the directory is full (64
// files), -2 no room in the flash, -3 the flash cannot be written, -4 not a valid name (1 to 19 characters, no
// spaces), -5 no file system (format in the console)
#pragma at 0x403C0824
int con_file_write(const char *c_name, const char *c_buf, int c_count);
// c_count bytes of the flash from c_address on into c_buf: 0 done, -1 the flash cannot be read there
#pragma at 0x403C0828
int con_flash_read(unsigned c_address, char *c_buf, int c_count);
// the arguments of the program: the rest of the line when the console started it as a command ("runs 5" in the
// console starts runs with "5"), the text of Run > Parameters for F9, "" without one
#pragma at 0x403C082C
char *con_args();

// println, print_int, put_hex, print_byte, print_mac, print_ip (lib\console_text.c)
#include "console_text.c"

// ---------- the pins: gpio_output, gpio_write (the same names on every board) ----------
// A pin as an output and its level; the registers differ from chip to chip, these functions not.

unsigned *con_gpio = (unsigned *)0x60004000;  // the GPIO registers (FUNCn_OUT_SEL_CFG from 0x554)
unsigned *con_iomux = (unsigned *)0x60009000;  // IO_MUX: GPIOn at 0x04 + 4 * n

// the pin an output (the function GPIO, a simple output of the GPIO matrix), low first
void con_gpio_write(int c_pin, int c_on);
void con_gpio_output(int c_pin) {
    if (c_pin < 0 || c_pin > 48)
        return;
    con_iomux[1 + c_pin] = 0x1800;  // MCU_SEL 1: GPIO, FUN_DRV 2
    con_gpio[0x554 / 4 + c_pin] = 0x100;  // FUNCn_OUT_SEL_CFG: the level of GPIO_OUT
    con_gpio_write(c_pin, 0);
    if (c_pin < 32)
        con_gpio[0x24 / 4] = (unsigned)(1 << c_pin);  // GPIO_ENABLE_W1TS
    else
        con_gpio[0x30 / 4] = (unsigned)(1 << (c_pin - 32));  // GPIO_ENABLE1_W1TS
}

// the pin high (c_on not 0) or low
void con_gpio_write(int c_pin, int c_on) {
    if (c_pin < 0 || c_pin > 48)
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
