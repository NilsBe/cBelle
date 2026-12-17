// Text and numbers for the terminal, the same on Windows and every board: println, print_int, put_hex, print_byte,
// print_mac, print_ip. console.c (of Windows and of each board) includes this file; they use its put_char and print.
// The names of the parameters and locals here begin with c_: in cBelle a local may not have the name of a global of
// the program that includes this file.

char con_digits[12];

// a text and a line end
void con_println(const char *c_s) {
    con_print(c_s);
    con_print("\r\n");
}

// a number in decimal
void con_print_int(int c_v) {
    if (c_v < 0) {
        con_put_char('-');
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
    con_print(c_p);
}

// a hex digit (0 .. 15)
void con_put_hex(int c_d) {
    if (c_d < 10) con_put_char('0' + c_d);
    else con_put_char('A' + c_d - 10);
}

// a byte as two hex digits
void con_print_byte(int c_b) {
    con_put_hex((c_b >> 4) & 15);
    con_put_hex(c_b & 15);
}

// the 6 bytes at c_p as a MAC: "02:12:34:56:78:9A"
void con_print_mac(char *c_p) {
    for (int c_i = 0; c_i < 6; c_i++) {
        if (c_i > 0) con_put_char(':');
        con_print_byte(c_p[c_i]);
    }
}

// the 4 bytes at c_p as an IPv4 address: "192.168.43.17"
void con_print_ip(char *c_p) {
    for (int c_i = 0; c_i < 4; c_i++) {
        if (c_i > 0) con_put_char('.');
        con_print_int(c_p[c_i]);
    }
}

// ---------- int main(int argc, char **argv) ----------
// cbelle calls con_main_args(&argc) at the start of such a main; argv[0] is the name of the program (con_program, ""
// on a board), the others are the words of args() (a text in "..." is one word, without its quotes), argv[argc] is 0.
// At most 64 arguments. On Linux, macOS and WebAssembly args() puts a blank between the arguments, so an argument with
// a blank in it becomes two there.
char con_program_name[260];
char *con_argv_list[65];
char con_argv_text[4096];

char *con_program() {
#if defined(_WIN32)
    char *c_p = GetCommandLineA();
    int c_end = ' ', c_n = 0;
    if (c_p[0] == '"') {
        c_end = '"';
        c_p = c_p + 1;
    }
    while (c_p[c_n] != 0 && c_p[c_n] != c_end && c_p[c_n] != '\t' && c_n < 259) {
        con_program_name[c_n] = c_p[c_n];
        c_n++;
    }
    con_program_name[c_n] = 0;
    return con_program_name;
#elif defined(__linux__) || defined(__APPLE__) || defined(__wasi__)
    con_args();
    return con_arg_line;
#else
    con_program_name[0] = 0;
    return con_program_name;
#endif
}

char **con_main_args(int *c_count) {
    char *c_p = con_args();
    int c_n = 0, c_k = 0;
    con_argv_list[0] = con_program();
    c_n = 1;
    while (1) {
        while (c_p[0] == ' ' || c_p[0] == '\t') c_p = c_p + 1;
        if (c_p[0] == 0 || c_n == 64 || c_k >= 4095) break;
        con_argv_list[c_n] = con_argv_text + c_k;
        c_n++;
        int c_quoted = 0;
        while (c_p[0] != 0 && (c_quoted || (c_p[0] != ' ' && c_p[0] != '\t'))) {
            if (c_p[0] == '"') c_quoted = !c_quoted;
            else if (c_k < 4094) {
                con_argv_text[c_k] = c_p[0];
                c_k++;
            }
            c_p = c_p + 1;
        }
        con_argv_text[c_k] = 0;
        c_k++;
    }
    con_argv_list[c_n] = 0;
    c_count[0] = c_n;
    return con_argv_list;
}
