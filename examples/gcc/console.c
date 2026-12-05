// The functions of console.c for a C compiler of the PC (gcc, clang, tcc): an example of examples/common translates
// with it unchanged, and examples_check.py compares its output with that of cbelle.
//     gcc -funsigned-char -fwrapv -w -I examples/gcc -o hello examples/common/hello.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void put_char(int c) {
    putchar(c);
}

void print(const char *s) {
    fputs(s, stdout);
}

void println(const char *s) {
    puts(s);
}

void print_int(int v) {
    printf("%d", v);
}

int millis() {
    return (int)(clock() * 1000 / CLOCKS_PER_SEC);
}

char no_args[1];

char *args() {
    return no_args;
}

int file_read(const char *name, char *buf, int offset, int count) {
    FILE *f = fopen(name, "rb");
    if (f == NULL)
        return -1;
    fseek(f, offset, SEEK_SET);
    int n = (int)fread(buf, 1, count, f);
    fclose(f);
    return n;
}

int file_size(const char *name) {
    FILE *f = fopen(name, "rb");
    if (f == NULL)
        return -1;
    fseek(f, 0, SEEK_END);
    int n = (int)ftell(f);
    fclose(f);
    return n;
}

int file_write(const char *name, const char *buf, int count) {
    FILE *f = fopen(name, "wb");
    if (f == NULL)
        return -1;
    int n = (int)fwrite(buf, 1, count, f);
    fclose(f);
    return n == count ? 0 : -1;
}

// a hex digit (0 to 15)
void put_hex(int d) {
    putchar(d < 10 ? '0' + d : 'A' + d - 10);
}

// a PC has no pins: the state of a pin as text, as lib/linux/console.c shows it
void gpio_write(int pin, int on) {
    printf("pin %d: %s\n", pin, on ? "on" : "off");
    fflush(stdout);
}

void gpio_output(int pin) {
    gpio_write(pin, 0);
}
