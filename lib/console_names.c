// The short names of the functions of the console, for a program with #include "console.c": print, println, millis
// ... are con_print, con_println, con_millis ... of console_core.c (the names <stdio.h> takes, so that a program with
// <stdio.h> alone may have a print or an args of its own, as in C). exit keeps its name (that of C). Each console.c
// includes this file after its console_core.c; led (the Picos) and rgb (the ESP32-S3 and the ESP32-S31) are named
// there.
#define console_version con_version
#define put_char con_put_char
#define get_char con_get_char
#define poll_char con_poll_char
#define print con_print
#define println con_println
#define print_int con_print_int
#define put_hex con_put_hex
#define print_byte con_print_byte
#define print_mac con_print_mac
#define print_ip con_print_ip
#define millis con_millis
#define args con_args
#define file_size con_file_size
#define file_read con_file_read
#define file_write con_file_write
#define flash_read con_flash_read
#define gpio_output con_gpio_output
#define gpio_write con_gpio_write
