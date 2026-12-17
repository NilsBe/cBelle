// The functions of the console of the Pico for a program that it starts (run in the console, Run in the Board
// Manager, F9 over the console; the Pico 2 has its own: lib\pico2\console.c), with the names of the consoles of the
// other boards: text to the terminal and
// from it, milliseconds, the files of the console, the LED, and exit. The console puts them at fixed places as code
// to call (from 0x20039E00, 16 bytes each; boards/pico/console.asm, jt_init): #pragma at, called as the Arm ABI
// calls (the arguments in r0 .. r3). The text goes to UART0 (the Debug Probe) and over the USB cable, as the text
// of the console. A program takes them with #include "console.c" (cbelle -I lib\pico -I lib).
// The names of the parameters and locals here begin with c_: in cBelle a local may not have the name of a global of
// the program that includes this file. The program names its target (#pragma target pico or pico2), not this file.

// the program ends at once, from any depth: the console says "Program ended (code n)"
#pragma at 0x20039E00
void exit(int c_code);

// which functions the console has: 3 (the ones here and wl_call of the WiFi; 2: without wl_call, 1: without led)
#pragma at 0x20039E10
int con_version();

// a byte to the terminal
#pragma at 0x20039E20
void con_put_char(int c_c);

// the next byte from the terminal: waits for it
#pragma at 0x20039E30
int con_get_char();

// the next byte from the terminal, -1 if none came
#pragma at 0x20039E40
int con_poll_char();

// a text up to its 0
#pragma at 0x20039E50
void con_print(const char *c_s);

// milliseconds since the start of the chip
#pragma at 0x20039E60
int con_millis();

// the length of a file of the console, -1 if there is none
#pragma at 0x20039E70
int con_file_size(const char *c_name);

// up to c_count bytes of the file from c_offset on into c_buf: how many (0 from its end on), -1 no such file
#pragma at 0x20039E80
int con_file_read(const char *c_name, char *c_buf, int c_offset, int c_count);

// a file with c_count bytes from c_buf (a new one, or a new text for one): 0 done, -1 the directory is full (64
// files), -2 no room in the flash, -3 the flash cannot be written, -4 not a valid name (1 to 19 characters, no
// spaces), -5 no file system (format in the console)
#pragma at 0x20039E90
int con_file_write(const char *c_name, const char *c_buf, int c_count);

// bytes of the flash: not yet on the Pico (the flash is readable at 0x10000000): -1
#pragma at 0x20039EA0
int con_flash_read(unsigned c_address, char *c_buf, int c_count);

// the arguments of the program: the rest of the line when the console started it as a command ("runs 5" in the
// console starts runs with "5"), "" for run
#pragma at 0x20039EB0
char *con_args();

// the LED of the board on (c_on not 0) or off: GPIO 25. The Pico W has its LED at its WiFi chip: the console
// switches it there (the first call starts the chip with its firmware when wlan on has not; without its files it
// says so once)
#pragma at 0x20039EC0
void con_led(int c_on);

// println, print_int, put_hex, print_byte, print_mac, print_ip
#include "console_text.c"

// ---------- the pins: gpio_output, gpio_write (the same names on every board) ----------
// A pin as an output and its level; the registers differ from chip to chip, these functions not. A W (Pico W, Pico
// 2 W) has pins at its WiFi chip too (the CYW43439), with the names of the datasheet: WL_GPIO0 is its GPIO 0, where
// the LED of the board hangs. Only the console talks to that chip: gpio_write switches it through led() (its first
// use starts the WiFi chip, about a second); on a board without it led() switches GPIO 25.
enum { WL_GPIO0 = 100 };

unsigned *con_sio = (unsigned *)0xD0000000;     // the SIO: the outputs of the pins
unsigned *con_io = (unsigned *)0x40014000;      // IO_BANK0: GPIOn_CTRL at 0x04 + 8 * n
unsigned *con_pads = (unsigned *)0x4001C000;    // PADS_BANK0: GPIOn at 0x04 + 4 * n

// the pin high (c_on not 0) or low
void con_gpio_write(int c_pin, int c_on) {
    if (c_pin == WL_GPIO0) {
        con_led(c_on);
        return;
    }
    if (c_pin < 0 || c_pin > 29) return;
    if (c_on) con_sio[0x14 / 4] = (unsigned)(1 << c_pin);       // GPIO_OUT_SET
    else con_sio[0x18 / 4] = (unsigned)(1 << c_pin);            // GPIO_OUT_CLR
}

// the pin an output of the SIO, low first (WL_GPIO0: nothing to do)
void con_gpio_output(int c_pin) {
    if (c_pin < 0 || c_pin > 29) return;
    con_pads[1 + c_pin] = 0x52;                                 // the input on, 4 mA, Schmitt trigger, no pulls
    con_io[1 + 2 * c_pin] = 5;                                  // FUNCSEL 5: the SIO
    con_gpio_write(c_pin, 0);
    con_sio[0x24 / 4] = (unsigned)(1 << c_pin);                 // GPIO_OE_SET
}
