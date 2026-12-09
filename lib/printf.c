// printf, sprintf and snprintf, with vprintf, vsprintf and vsnprintf, for every target and the same text on each: on
// a PC and on the boards the text goes out through print() and put_char() of console.c, so #include "console.c"
// comes first. The conversions of C without the floating ones: %d %i %u %o %x %X %c %s %p %%, the flags - + space
// # 0, a width and a precision (both also *), the sizes hh h l j z t (l is an int: cBelle has no long) and on the
// targets of 64 bits ll (a long long). %p writes 0x and the hex digits, (nil) for 0, as glibc does. Not here: %f %e
// %g %a (cBelle has no float) and %n. A program that imports printf from a DLL (#pragma import) does not need this.
// The names of the globals, parameters and locals begin with pf_: in cBelle a local may not have the name of a
// global of the program that includes this file.

#include <stdarg.h>

char pf_buf[64];    // the text for the console: up to 63 bytes and the 0 behind them
int pf_used = 0;    // the bytes in pf_buf
int pf_into = 0;    // 1: sprintf and snprintf, the text goes to pf_to; 0: to the console
char *pf_to = 0;    // where the next byte goes
int pf_room = 0;    // snprintf: the bytes still free at pf_to, its 0 included; -1: sprintf, without a limit
int pf_count = 0;   // the bytes of the whole text so far (what printf returns, also those snprintf leaves out)

// the conversion being written
int pf_left = 0;    // '-': the text first in its field, spaces behind it
int pf_zero = 0;    // '0': zeros in front of the digits instead of spaces
int pf_sign = 0;    // '+' or ' ': this in front of a number that is not negative; 0 without
int pf_alt = 0;     // '#': 0x in front of hex, a 0 in front of octal
int pf_width = 0;   // the field at least this wide
int pf_prec = -1;   // the digits at least (a number), the bytes at most (%s); -1 without

// the console gets what pf_buf holds
void pf_flush() {
    pf_buf[pf_used] = 0;
    print(pf_buf);
    pf_used = 0;
}

// one byte of the text
void pf_put(int pf_c) {
    pf_count++;
    if (pf_into) {
        if (pf_room < 0 || pf_room > 1) {
            *pf_to = pf_c;
            pf_to++;
            if (pf_room > 0)
                pf_room--;
        }
        return;
    }
    if (pf_c == 0) {        // print() ends at a 0: this one goes alone
        pf_flush();
        put_char(0);
        return;
    }
    pf_buf[pf_used] = pf_c;
    pf_used++;
    if (pf_used == 63)
        pf_flush();
}

// pf_n times the byte pf_c (none for 0 or less)
void pf_pad(int pf_c, int pf_n) {
    while (pf_n > 0) {
        pf_put(pf_c);
        pf_n--;
    }
}

// the bytes of a text up to its 0
void pf_text(const char *pf_s) {
    while (*pf_s != 0) {
        pf_put(*pf_s);
        pf_s++;
    }
}

// a number in its field: pf_front ('-', '+', ' ' or 0) and pf_pre ("", "0x", "0X") in front of the pf_n digits at
// pf_d; zeros up to the precision, then the width with spaces, or with zeros behind the sign ('0' without a precision)
void pf_field(int pf_front, const char *pf_pre, const char *pf_d, int pf_n) {
    int pf_zeros = 0;
    if (pf_prec > pf_n)
        pf_zeros = pf_prec - pf_n;
    int pf_pre_n = 0;
    while (pf_pre[pf_pre_n] != 0)
        pf_pre_n++;
    int pf_fill = pf_width - pf_zeros - pf_n - pf_pre_n;
    if (pf_front != 0)
        pf_fill--;
    int pf_zero_fill = pf_zero && !pf_left && pf_prec < 0;
    if (!pf_left && !pf_zero_fill)
        pf_pad(' ', pf_fill);
    if (pf_front != 0)
        pf_put(pf_front);
    pf_text(pf_pre);
    if (pf_zero_fill)
        pf_pad('0', pf_fill);
    pf_pad('0', pf_zeros);
    for (int pf_i = 0; pf_i < pf_n; pf_i++)
        pf_put(pf_d[pf_i]);
    if (pf_left)
        pf_pad(' ', pf_fill);
}

// the digits of pf_v in base 8, 10 or 16 into pf_d (room for 24), the highest first; their number. Precision 0 and
// the value 0: no digit, as in C
int pf_digits(unsigned pf_v, unsigned pf_base, int pf_upper, char *pf_d) {
    char *pf_hex = "0123456789abcdef";
    if (pf_upper)
        pf_hex = "0123456789ABCDEF";
    char pf_back[24];
    int pf_n = 0;
    while (pf_v != 0 || (pf_n == 0 && pf_prec != 0)) {
        pf_back[pf_n] = pf_hex[(int)(pf_v % pf_base)];
        pf_n++;
        pf_v = pf_v / pf_base;
    }
    for (int pf_i = 0; pf_i < pf_n; pf_i++)
        pf_d[pf_i] = pf_back[pf_n - 1 - pf_i];
    return pf_n;
}

#if defined(__x86_64__) || defined(__aarch64__)
// the same for a value of 64 bits
int pf_digits64(unsigned long long pf_v, unsigned long long pf_base, int pf_upper, char *pf_d) {
    char *pf_hex = "0123456789abcdef";
    if (pf_upper)
        pf_hex = "0123456789ABCDEF";
    char pf_back[24];
    int pf_n = 0;
    while (pf_v != 0 || (pf_n == 0 && pf_prec != 0)) {
        pf_back[pf_n] = pf_hex[(int)(pf_v % pf_base)];
        pf_n++;
        pf_v = pf_v / pf_base;
    }
    for (int pf_i = 0; pf_i < pf_n; pf_i++)
        pf_d[pf_i] = pf_back[pf_n - 1 - pf_i];
    return pf_n;
}
#endif

// an unsigned number with %u, %o, %x or %X (pf_c): the prefix of '#', then the field
void pf_unsigned(int pf_c, int pf_zero_value, char *pf_d, int pf_n) {
    if (pf_alt && pf_c == 'o' && (pf_n == 0 || pf_d[0] != '0')) {   // # with octal: a 0 in front, as one more digit
        if (pf_prec <= pf_n)
            pf_prec = pf_n + 1;
    }
    if (pf_alt && pf_c == 'x' && !pf_zero_value)
        pf_field(0, "0x", pf_d, pf_n);
    else if (pf_alt && pf_c == 'X' && !pf_zero_value)
        pf_field(0, "0X", pf_d, pf_n);
    else
        pf_field(0, "", pf_d, pf_n);
}

// the base of the conversion pf_c
unsigned pf_base_of(int pf_c) {
    if (pf_c == 'o')
        return 8;
    if (pf_c == 'x' || pf_c == 'X')
        return 16;
    return 10;
}

// the text of pf_format with the arguments of pf_ap, through pf_put; the number of its bytes
int pf_format(const char *pf_f, va_list pf_ap) {
    pf_count = 0;
    while (*pf_f != 0) {
        if (*pf_f != '%') {
            pf_put(*pf_f);
            pf_f++;
            continue;
        }
        const char *pf_start = pf_f;    // an unknown conversion is written as it stands
        pf_f++;
        pf_left = 0;
        pf_zero = 0;
        pf_sign = 0;
        pf_alt = 0;
        pf_width = 0;
        pf_prec = -1;
        while (1) {                     // the flags, in any order
            if (*pf_f == '-')
                pf_left = 1;
            else if (*pf_f == '0')
                pf_zero = 1;
            else if (*pf_f == '+')
                pf_sign = '+';
            else if (*pf_f == ' ') {
                if (pf_sign == 0)
                    pf_sign = ' ';
            } else if (*pf_f == '#')
                pf_alt = 1;
            else
                break;
            pf_f++;
        }
        if (*pf_f == '*') {             // the width from an argument; a negative one is '-' and its amount
            pf_width = va_arg(pf_ap, int);
            if (pf_width < 0) {
                pf_left = 1;
                pf_width = -pf_width;
            }
            pf_f++;
        } else {
            while (*pf_f >= '0' && *pf_f <= '9') {
                pf_width = pf_width * 10 + *pf_f - '0';
                pf_f++;
            }
        }
        if (*pf_f == '.') {             // the precision; a negative one from * counts as none
            pf_f++;
            pf_prec = 0;
            if (*pf_f == '*') {
                pf_prec = va_arg(pf_ap, int);
                if (pf_prec < 0)
                    pf_prec = -1;
                pf_f++;
            } else {
                while (*pf_f >= '0' && *pf_f <= '9') {
                    pf_prec = pf_prec * 10 + *pf_f - '0';
                    pf_f++;
                }
            }
        }
        int pf_size = 0;                // 1: hh, 2: h, 8: ll
        if (*pf_f == 'h') {
            pf_size = 2;
            pf_f++;
            if (*pf_f == 'h') {
                pf_size = 1;
                pf_f++;
            }
        } else if (*pf_f == 'l') {
            pf_f++;
            if (*pf_f == 'l') {
                pf_size = 8;
                pf_f++;
            }
        } else if (*pf_f == 'j' || *pf_f == 'z' || *pf_f == 't')
            pf_f++;
        int pf_c = *pf_f;
        if (pf_c == 0)
            break;
        pf_f++;
        char pf_d[24];
        if (pf_c == '%')
            pf_put('%');
        else if (pf_c == 'c') {
            char pf_one[1];
            pf_one[0] = va_arg(pf_ap, int);
            pf_prec = -1;
            pf_zero = 0;
            pf_field(0, "", pf_one, 1);
        } else if (pf_c == 's') {
            const char *pf_s = va_arg(pf_ap, const char *);
            if (pf_s == 0)
                pf_s = "(null)";
            int pf_n = 0;
            while (pf_s[pf_n] != 0 && (pf_prec < 0 || pf_n < pf_prec))
                pf_n++;
            pf_prec = -1;
            pf_zero = 0;
            pf_field(0, "", pf_s, pf_n);
        } else if (pf_c == 'p') {
            char *pf_p = va_arg(pf_ap, char *);
            pf_prec = -1;
            pf_zero = 0;
            if (pf_p == 0)
                pf_field(0, "", "(nil)", 5);
            else {
#if defined(__x86_64__) || defined(__aarch64__)
                pf_field(0, "0x", pf_d, pf_digits64((unsigned long long)pf_p, 16, 0, pf_d));
#else
                pf_field(0, "0x", pf_d, pf_digits((unsigned)pf_p, 16, 0, pf_d));
#endif
            }
        } else if (pf_c == 'd' || pf_c == 'i') {
#if defined(__x86_64__) || defined(__aarch64__)
            if (pf_size == 8) {
                long long pf_w = va_arg(pf_ap, long long);
                int pf_front64 = pf_sign;
                unsigned long long pf_m = (unsigned long long)pf_w;
                if (pf_w < 0) {
                    pf_front64 = '-';
                    pf_m = ~pf_m + 1;
                }
                pf_field(pf_front64, "", pf_d, pf_digits64(pf_m, 10, 0, pf_d));
                continue;
            }
#endif
            int pf_v = va_arg(pf_ap, int);
            if (pf_size == 1)
                pf_v = ((pf_v & 255) ^ 128) - 128;
            else if (pf_size == 2)
                pf_v = ((pf_v & 65535) ^ 32768) - 32768;
            int pf_front = pf_sign;
            unsigned pf_u = (unsigned)pf_v;
            if (pf_v < 0) {
                pf_front = '-';
                pf_u = ~pf_u + 1;
            }
            pf_field(pf_front, "", pf_d, pf_digits(pf_u, 10, 0, pf_d));
        } else if (pf_c == 'u' || pf_c == 'o' || pf_c == 'x' || pf_c == 'X') {
#if defined(__x86_64__) || defined(__aarch64__)
            if (pf_size == 8) {
                unsigned long long pf_x = va_arg(pf_ap, unsigned long long);
                int pf_n64 = pf_digits64(pf_x, (unsigned long long)pf_base_of(pf_c), pf_c == 'X', pf_d);
                pf_unsigned(pf_c, pf_x == 0, pf_d, pf_n64);
                continue;
            }
#endif
            unsigned pf_x = va_arg(pf_ap, unsigned);
            if (pf_size == 1)
                pf_x = pf_x & 255;
            else if (pf_size == 2)
                pf_x = pf_x & 65535;
            pf_unsigned(pf_c, pf_x == 0, pf_d, pf_digits(pf_x, pf_base_of(pf_c), pf_c == 'X', pf_d));
        } else {
            while (pf_start < pf_f) {
                pf_put(*pf_start);
                pf_start++;
            }
        }
    }
    return pf_count;
}

// the text to the console
int vprintf(const char *pf_format_text, va_list pf_ap) {
    pf_into = 0;
    int pf_n = pf_format(pf_format_text, pf_ap);
    if (pf_used > 0)
        pf_flush();
    return pf_n;
}

int printf(const char *pf_format_text, ...) {
    va_list pf_ap;
    va_start(pf_ap, pf_format_text);
    int pf_n = vprintf(pf_format_text, pf_ap);
    va_end(pf_ap);
    return pf_n;
}

// the text into pf_s, with a 0 behind it; pf_s must have room for it
int vsprintf(char *pf_s, const char *pf_format_text, va_list pf_ap) {
    pf_into = 1;
    pf_to = pf_s;
    pf_room = -1;
    int pf_n = pf_format(pf_format_text, pf_ap);
    *pf_to = 0;
    pf_into = 0;
    return pf_n;
}

int sprintf(char *pf_s, const char *pf_format_text, ...) {
    va_list pf_ap;
    va_start(pf_ap, pf_format_text);
    int pf_n = vsprintf(pf_s, pf_format_text, pf_ap);
    va_end(pf_ap);
    return pf_n;
}

// at most pf_size - 1 bytes of the text into pf_s and a 0 behind them (nothing for pf_size 0); the number of bytes
// of the whole text, so a result of pf_size or more says the text was cut
int vsnprintf(char *pf_s, int pf_size, const char *pf_format_text, va_list pf_ap) {
    pf_into = 1;
    pf_to = pf_s;
    pf_room = pf_size;
    int pf_n = pf_format(pf_format_text, pf_ap);
    if (pf_size > 0)
        *pf_to = 0;
    pf_into = 0;
    return pf_n;
}

int snprintf(char *pf_s, int pf_size, const char *pf_format_text, ...) {
    va_list pf_ap;
    va_start(pf_ap, pf_format_text);
    int pf_n = vsnprintf(pf_s, pf_size, pf_format_text, pf_ap);
    va_end(pf_ap);
    return pf_n;
}
