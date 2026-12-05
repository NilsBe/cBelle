// Text and numbers for the terminal, the same on Windows and every board: println, print_int, put_hex, print_byte,
// print_mac, print_ip. console.c (of Windows and of each board) includes this file; they use its put_char and print.
// The names of the parameters and locals here begin with c_: in cBelle a local may not have the name of a global of
// the program that includes this file.

char con_digits[12];

// a text and a line end
void println(const char *c_s) {
    print(c_s);
    print("\r\n");
}

// a number in decimal
void print_int(int c_v) {
    if (c_v < 0) {
        put_char('-');
        c_v = 0 - c_v;
    }
    char *c_p = con_digits + 11;
    c_p[0] = 0;
    while (1) {
        c_p = c_p - 1;
        c_p[0] = '0' + (int)((unsigned)c_v % 10);
        c_v = (int)((unsigned)c_v / 10);
        if (c_v == 0) break;
    }
    print(c_p);
}

// a hex digit (0 .. 15)
void put_hex(int c_d) {
    if (c_d < 10) put_char('0' + c_d);
    else put_char('A' + c_d - 10);
}

// a byte as two hex digits
void print_byte(int c_b) {
    put_hex((c_b >> 4) & 15);
    put_hex(c_b & 15);
}

// the 6 bytes at c_p as a MAC: "02:12:34:56:78:9A"
void print_mac(char *c_p) {
    for (int c_i = 0; c_i < 6; c_i++) {
        if (c_i > 0) put_char(':');
        print_byte(c_p[c_i]);
    }
}

// the 4 bytes at c_p as an IPv4 address: "192.168.43.17"
void print_ip(char *c_p) {
    for (int c_i = 0; c_i < 4; c_i++) {
        if (c_i > 0) put_char('.');
        print_int(c_p[c_i]);
    }
}
