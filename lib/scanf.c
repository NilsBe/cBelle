// scanf, sscanf and fscanf, with vscanf, vsscanf and vfscanf, for every target (lib/include/stdio.h): they read from
// stdin, a string or a FILE of stdio.c. The conversions of C: %d %i %u %o %x %X %c %s %[...] (also %[^...]) %n %p %%,
// a * (read, not assigned), a width and the sizes hh h l (a long: an int in cBelle) and ll (a long long, on x86, x64,
// ARM64 and WebAssembly); there also %f %e %g %E %G %a (float *, with l a double *) as strtof and strtod read them
// (fp_strtod.c, without the names of C: a program may have an atof of its own). A space in the
// format takes any white space of the input; another byte must come as it is. The value: the conversions assigned,
// EOF when the input ended before the first one. As glibc: a number too big for its type keeps its lowest bits, %i
// reads 0x.. as hex and 0.. as octal. Not here: %ls, %Lf, %m. The names of the globals, parameters and locals begin
// with sc_ (a local may not have the name of a global of the program that includes this file).

#include <stdarg.h>
#include "fp_strtod.c"

// the input (no globals: a program without scanf keeps its bytes)
struct sc_input {
    FILE *sc_file;          // the FILE being read, 0: the string sc_text
    const char *sc_text;    // sscanf: the next byte of the string
    int sc_read;            // the bytes taken so far (%n)
};

// the next byte of the input, EOF (-1) at its end
int sc_get(struct sc_input *sc_in) {
    int sc_c = -1;
    if (sc_in->sc_file) sc_c = fgetc(sc_in->sc_file);
    else if (*sc_in->sc_text != 0) {
        sc_c = *sc_in->sc_text & 255;
        sc_in->sc_text++;
    }
    if (sc_c >= 0) sc_in->sc_read++;
    return sc_c;
}

// byte sc_c back into the input (EOF: nothing)
void sc_unget(struct sc_input *sc_in, int sc_c) {
    if (sc_c < 0) return;
    sc_in->sc_read--;
    if (sc_in->sc_file) ungetc(sc_c, sc_in->sc_file);
    else sc_in->sc_text--;
}

int sc_space(int sc_c) {
    return sc_c == ' ' || (sc_c >= 9 && sc_c <= 13);
}

// the white space of the input skipped: the byte behind it (not taken back)
int sc_skip(struct sc_input *sc_in) {
    int sc_c = sc_get(sc_in);
    while (sc_space(sc_c)) sc_c = sc_get(sc_in);
    return sc_c;
}

// the value of digit sc_c in base sc_base, -1 if it is none
int sc_digit(int sc_c, int sc_base) {
    int sc_v = 99;
    if (sc_c >= '0' && sc_c <= '9') sc_v = sc_c - '0';
    else if (sc_c >= 'a' && sc_c <= 'z') sc_v = sc_c - 'a' + 10;
    else if (sc_c >= 'A' && sc_c <= 'Z') sc_v = sc_c - 'A' + 10;
    if (sc_v >= sc_base) return -1;
    return sc_v;
}

// byte sc_c is in the set of %[...] from sc_set to the "]" (a "]" right behind [ or [^ belongs to the set; a-z is a
// range)
int sc_in_set(const char *sc_set, int sc_c) {
    int sc_not = 0, sc_hit = 0;
    if (*sc_set == '^') {
        sc_not = 1;
        sc_set++;
    }
    int sc_first = 1;
    while (*sc_set != 0 && (*sc_set != ']' || sc_first)) {
        int sc_a = *sc_set & 255;
        if (sc_set[1] == '-' && sc_set[2] != ']' && sc_set[2] != 0) {
            if (sc_c >= sc_a && sc_c <= (sc_set[2] & 255)) sc_hit = 1;
            sc_set += 3;
        } else {
            if (sc_c == sc_a) sc_hit = 1;
            sc_set++;
        }
        sc_first = 0;
    }
    return sc_hit != sc_not;
}

#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
// The bytes of a number of strtod at the input into sc_buf (at most sc_width, at most 63): a sign, digits with a
// point, an exponent e with its sign and digits; inf, nan; hex with 0x and an exponent p. The bytes taken, 0: none
// that make a number.
int sc_float_text(struct sc_input *sc_in, char *sc_buf, int sc_width) {
    int sc_n = 0, sc_digits = 0, sc_c = sc_get(sc_in), sc_hex = 0;
    if (sc_width <= 0 || sc_width > 63) sc_width = 63;
    if ((sc_c == '+' || sc_c == '-') && sc_n < sc_width) {
        sc_buf[sc_n++] = sc_c;
        sc_c = sc_get(sc_in);
    }
    if ((sc_c == 'i' || sc_c == 'I' || sc_c == 'n' || sc_c == 'N') && sc_n < sc_width) {
        // inf, infinity, nan: the letters as far as they go
        while (sc_n < sc_width && sc_digit(sc_c, 36) >= 10) {
            sc_buf[sc_n++] = sc_c;
            sc_c = sc_get(sc_in);
        }
        sc_unget(sc_in, sc_c);
        sc_buf[sc_n] = 0;
        return sc_n;
    }
    if (sc_c == '0' && sc_n < sc_width) {
        sc_buf[sc_n++] = sc_c;
        sc_digits = 1;
        sc_c = sc_get(sc_in);
        if ((sc_c == 'x' || sc_c == 'X') && sc_n < sc_width) {
            sc_buf[sc_n++] = sc_c;
            sc_c = sc_get(sc_in);
            sc_hex = 1;
        }
    }
    int sc_base = 10;
    if (sc_hex) sc_base = 16;
    while (sc_n < sc_width && sc_digit(sc_c, sc_base) >= 0) {
        sc_buf[sc_n++] = sc_c;
        sc_digits = 1;
        sc_c = sc_get(sc_in);
    }
    if (sc_c == '.' && sc_n < sc_width) {
        sc_buf[sc_n++] = sc_c;
        sc_c = sc_get(sc_in);
        while (sc_n < sc_width && sc_digit(sc_c, sc_base) >= 0) {
            sc_buf[sc_n++] = sc_c;
            sc_digits = 1;
            sc_c = sc_get(sc_in);
        }
    }
    if (sc_digits && sc_n < sc_width && ((!sc_hex && (sc_c == 'e' || sc_c == 'E')) ||
                                         (sc_hex && (sc_c == 'p' || sc_c == 'P')))) {
        sc_buf[sc_n++] = sc_c;
        sc_c = sc_get(sc_in);
        if ((sc_c == '+' || sc_c == '-') && sc_n < sc_width) {
            sc_buf[sc_n++] = sc_c;
            sc_c = sc_get(sc_in);
        }
        while (sc_n < sc_width && sc_c >= '0' && sc_c <= '9') {
            sc_buf[sc_n++] = sc_c;
            sc_c = sc_get(sc_in);
        }
    }
    sc_unget(sc_in, sc_c);
    sc_buf[sc_n] = 0;
    if (!sc_digits) return 0;
    return sc_n;
}
#endif

// %c, %s, %[...] into sc_dest (0: read, not assigned): 1, 0 for none that fit, -1 at the end of the input
int sc_chars(struct sc_input *sc_in, int sc_conv, const char *sc_set, int sc_width, char *sc_dest) {
    int sc_n = 0, sc_c = 0;
    if (sc_conv == 'c') {
        // sc_width bytes (1 without), no white space skipped, no 0 behind them
        if (sc_width == 0) sc_width = 1;
        while (sc_n < sc_width) {
            sc_c = sc_get(sc_in);
            if (sc_c < 0) break;
            if (sc_dest) sc_dest[sc_n] = sc_c;
            sc_n++;
        }
        if (sc_n == 0) return -1;
        return 1;
    }
    if (sc_conv == 's') {
        // white space first, then the bytes up to the next white space
        sc_c = sc_skip(sc_in);
        if (sc_c < 0) return -1;
        while (sc_c >= 0 && !sc_space(sc_c) && (sc_width == 0 || sc_n < sc_width)) {
            if (sc_dest) sc_dest[sc_n] = sc_c;
            sc_n++;
            sc_c = sc_get(sc_in);
        }
    } else {
        // %[: the bytes of the set, at least one
        sc_c = sc_get(sc_in);
        while (sc_c >= 0 && (sc_width == 0 || sc_n < sc_width) && sc_in_set(sc_set, sc_c)) {
            if (sc_dest) sc_dest[sc_n] = sc_c;
            sc_n++;
            sc_c = sc_get(sc_in);
        }
    }
    sc_unget(sc_in, sc_c);
    if (sc_n == 0) {
        if (sc_c < 0) return -1;
        return 0;
    }
    if (sc_dest) sc_dest[sc_n] = 0;
    return 1;
}

// %d %i %u %o %x %X %p into sc_dest (0: not assigned) of size sc_size (hh -2, h -1, ll 2): 1, 0 for no digits
int sc_integer(struct sc_input *sc_in, int sc_conv, int sc_width, int sc_size, void *sc_dest) {
    int sc_base = 10;
    if (sc_conv == 'o') sc_base = 8;
    else if (sc_conv == 'x' || sc_conv == 'X' || sc_conv == 'p') sc_base = 16;
    else if (sc_conv == 'i') sc_base = 0;
    int sc_n = 0, sc_minus = 0, sc_digits = 0;
    if (sc_width == 0) sc_width = -1;
    int sc_c = sc_get(sc_in);
    if (sc_c == '+' || sc_c == '-') {
        sc_minus = sc_c == '-';
        sc_n++;
        sc_c = sc_get(sc_in);
    }
    if ((sc_base == 0 || sc_base == 16) && sc_c == '0' && sc_n != sc_width) {
        // 0x in front of hex; %i: 0x hex, 0 octal
        sc_n++;
        sc_digits = 1;
        sc_c = sc_get(sc_in);
        if ((sc_c == 'x' || sc_c == 'X') && sc_n != sc_width) {
            sc_n++;
            sc_c = sc_get(sc_in);
            sc_base = 16;
            sc_digits = 0;
        } else if (sc_base == 0) sc_base = 8;
    }
    if (sc_base == 0) sc_base = 10;
    unsigned sc_v = 0, sc_high = 0;     // sc_high: a long long, the bits above 32 (ll)
    while (sc_n != sc_width && sc_digit(sc_c, sc_base) >= 0) {
        unsigned sc_d = (unsigned)sc_digit(sc_c, sc_base);
#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
        if (__cbelle_wide) {
            unsigned long long sc_w = ((unsigned long long)sc_high << 32 | sc_v) * sc_base + sc_d;
            sc_high = (unsigned)(sc_w >> 32);
        }
#endif
        sc_v = sc_v * (unsigned)sc_base + sc_d;
        sc_n++;
        sc_digits = 1;
        sc_c = sc_get(sc_in);
    }
    sc_unget(sc_in, sc_c);
    if (!sc_digits) return 0;
    if (!sc_dest) return 1;
    if (sc_minus) {
        sc_v = 0 - sc_v;
        sc_high = ~sc_high;
        if (sc_v == 0) sc_high++;
    }
#if defined(__LP64__)
    // %ld: a long has 64 bits on Linux and macOS of 64 bits (only a program with them has a long)
    if (__cbelle_wide) {
        if (sc_size == 1)
            sc_size = 2;
    }
#endif
    if (sc_size >= 2) {
#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
        if (__cbelle_wide) *(unsigned long long *)sc_dest = (unsigned long long)sc_high << 32 | sc_v;
#endif
    } else if (sc_size == -2) *(char *)sc_dest = sc_v;
    else if (sc_size == -1) *(short *)sc_dest = sc_v;
    else *(unsigned *)sc_dest = sc_v;
    return 1;
}

// %f %e %g %a (and in capitals) into sc_dest (0: not assigned), a double * with l, else a float *: 1, 0 for none
int sc_floating(struct sc_input *sc_in, int sc_width, int sc_size, void *sc_dest) {
    int sc_ok = 0;
#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
    if (__cbelle_float) {
        char sc_buf[64];
        if (sc_float_text(sc_in, sc_buf, sc_width) > 0) {
            sc_ok = 1;
            if (sc_dest && sc_size > 0) *(unsigned long long *)sc_dest = fp_strtod_bits(sc_buf, 0);
            else if (sc_dest) *(unsigned *)sc_dest = fp_strtof_bits(sc_buf, 0);
        }
    }
#endif
    return sc_ok;
}

// The format sc_f with the places in sc_ap, the input sc_in: the conversions assigned, EOF (-1) when the input
// ended before the first one
int sc_format(struct sc_input *sc_in, const char *sc_f, va_list sc_ap) {
    int sc_done = 0, sc_any = 0;    // assigned; a conversion read (not EOF at the first)
    sc_in->sc_read = 0;
    while (*sc_f != 0) {
        int sc_fc = *sc_f & 255;
        if (sc_space(sc_fc)) {
            sc_unget(sc_in, sc_skip(sc_in));
            sc_f++;
            continue;
        }
        if (sc_fc != '%' || sc_f[1] == '%') {
            // a byte as it is (%% a %), white space in front of %% skipped as glibc does it
            if (sc_fc == '%') sc_f++;
            int sc_c = sc_get(sc_in);
            if (sc_fc == '%') {
                while (sc_space(sc_c)) sc_c = sc_get(sc_in);
            }
            if (sc_c != sc_fc) {
                sc_unget(sc_in, sc_c);
                if (sc_c < 0 && !sc_any) return -1;
                return sc_done;
            }
            sc_f++;
            continue;
        }
        sc_f++;
        int sc_skip_it = 0, sc_width = 0, sc_size = 0;     // *; the width (0: any); hh -2, h -1, l 1, ll 2
        if (*sc_f == '*') {
            sc_skip_it = 1;
            sc_f++;
        }
        while (*sc_f >= '0' && *sc_f <= '9') {
            sc_width = sc_width * 10 + (*sc_f - '0');
            sc_f++;
        }
        while (*sc_f == 'h' || *sc_f == 'l' || *sc_f == 'L' || *sc_f == 'j' || *sc_f == 'z' || *sc_f == 't') {
            if (*sc_f == 'h') sc_size--;
            else if (*sc_f == 'l' || *sc_f == 'L') sc_size++;
            sc_f++;
        }
        int sc_conv = *sc_f & 255;
        if (sc_conv == 0) return sc_done;
        sc_f++;
        const char *sc_set = sc_f;      // %[: the set
        if (sc_conv == '[') {
            if (*sc_f == '^') sc_f++;
            if (*sc_f == ']') sc_f++;
            while (*sc_f != 0 && *sc_f != ']') sc_f++;
            if (*sc_f == ']') sc_f++;
        }
        void *sc_dest = 0;
        if (!sc_skip_it) sc_dest = va_arg(sc_ap, void *);
        if (sc_conv == 'n') {
            if (sc_dest) *(int *)sc_dest = sc_in->sc_read;
            continue;
        }
        int sc_r = 0;
        if (sc_conv == 'c' || sc_conv == 's' || sc_conv == '[') sc_r = sc_chars(sc_in, sc_conv, sc_set, sc_width, sc_dest);
        else {
            // a number: white space first
            int sc_c = sc_skip(sc_in);
            sc_unget(sc_in, sc_c);
            if (sc_c < 0) sc_r = -1;
            else if (sc_conv == 'f' || sc_conv == 'e' || sc_conv == 'g' || sc_conv == 'a' || sc_conv == 'E' ||
                     sc_conv == 'G' || sc_conv == 'A' || sc_conv == 'F')
                sc_r = sc_floating(sc_in, sc_width, sc_size, sc_dest);
            else if (sc_conv == 'd' || sc_conv == 'i' || sc_conv == 'u' || sc_conv == 'o' || sc_conv == 'x' ||
                     sc_conv == 'X' || sc_conv == 'p')
                sc_r = sc_integer(sc_in, sc_conv, sc_width, sc_size, sc_dest);
        }
        if (sc_r < 0 && !sc_any) return -1;
        if (sc_r <= 0) return sc_done;
        sc_any = 1;
        if (sc_dest) sc_done++;
    }
    return sc_done;
}

int vsscanf(const char *sc_s, const char *sc_format_text, va_list sc_ap) {
    struct sc_input sc_in;
    sc_in.sc_file = 0;
    sc_in.sc_text = sc_s;
    return sc_format(&sc_in, sc_format_text, sc_ap);
}

int sscanf(const char *sc_s, const char *sc_format_text, ...) {
    va_list sc_ap;
    va_start(sc_ap, sc_format_text);
    int sc_n = vsscanf(sc_s, sc_format_text, sc_ap);
    va_end(sc_ap);
    return sc_n;
}

int vfscanf(FILE *sc_f, const char *sc_format_text, va_list sc_ap) {
    struct sc_input sc_in;
    sc_in.sc_file = sc_f;
    sc_in.sc_text = 0;
    return sc_format(&sc_in, sc_format_text, sc_ap);
}

int fscanf(FILE *sc_f, const char *sc_format_text, ...) {
    va_list sc_ap;
    va_start(sc_ap, sc_format_text);
    int sc_n = vfscanf(sc_f, sc_format_text, sc_ap);
    va_end(sc_ap);
    return sc_n;
}

int vscanf(const char *sc_format_text, va_list sc_ap) {
    return vfscanf(stdin, sc_format_text, sc_ap);
}

int scanf(const char *sc_format_text, ...) {
    va_list sc_ap;
    va_start(sc_ap, sc_format_text);
    int sc_n = vfscanf(stdin, sc_format_text, sc_ap);
    va_end(sc_ap);
    return sc_n;
}
