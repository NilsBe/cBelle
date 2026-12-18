// printf, sprintf and snprintf, with vprintf, vsprintf and vsnprintf, for every target and the same text on each: on a
// PC and on the boards the text goes out through con_print() and con_put_char() of console_core.c, which comes
// first (fprintf of stdio.c through pf_out into a FILE). The conversions of C: %d %i %u %o %x %X %c %s %p %%, the flags
// - + space # 0, a width and a precision (both also *), the sizes hh h l j z t (l: a long, an int in cBelle) and ll (a
// long long) on x86, x64, ARM64 and WebAssembly; there also %f %F %e %E %g %G %a %A for a double, exactly as glibc
// writes them (pf_double). %p writes 0x and the hex digits, (nil) for 0, as glibc does. Not here: %n, %Lf. A program
// that imports printf from a DLL (#pragma import) does not need this. The names of the globals, parameters and locals
// begin with pf_: in cBelle a local may not have the name of a global of the program that includes this file.

#include <stdarg.h>

char pf_buf[64];    // the text for the console: up to 63 bytes and the 0 behind them
int pf_used = 0;    // the bytes in pf_buf
int pf_into = 0;    // 1: sprintf and snprintf, the text goes to pf_to; 0: to the console
char *pf_to = 0;    // where the next byte goes
int pf_room = 0;    // snprintf: the bytes still free at pf_to, its 0 included; -1: sprintf, without a limit
int pf_count = 0;   // the bytes of the whole text so far (what printf returns, also those snprintf leaves out)
void (*pf_out)(const char *, int) = 0;  // fprintf (stdio.c): where the text goes instead of the console

// the conversion being written
int pf_left = 0;    // '-': the text first in its field, spaces behind it
int pf_zero = 0;    // '0': zeros in front of the digits instead of spaces
int pf_sign = 0;    // '+' or ' ': this in front of a number that is not negative; 0 without
int pf_alt = 0;     // '#': 0x in front of hex, a 0 in front of octal
int pf_width = 0;   // the field at least this wide
int pf_prec = -1;   // the digits at least (a number), the bytes at most (%s); -1 without

// the console gets what pf_buf holds (fprintf: pf_out)
void pf_flush() {
    pf_buf[pf_used] = 0;
    if (pf_out)
        pf_out(pf_buf, pf_used);
    else
        con_print(pf_buf);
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
    if (pf_c == 0 && !pf_out) {     // print() ends at a 0: this one goes alone
        pf_flush();
        con_put_char(0);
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

#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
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

#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
// %f %F %e %E %g %G %a %A on the bits of a double (IEEE 754, 64 bits), exactly as glibc writes them: the decimal value
// of a double is finite (at most 309 digits in front of the point, 1074 behind it), cut and rounded half to even on
// the exact value. The integer part (pf_w, words of 32 bits, the lowest first) gives its digits by dividing by 10^9,
// the fraction (pf_f: pf_fw words behind the point, one more above them) its next nine digits by multiplying by 10^9.
// The digits (0 to 9, not '0' to '9') go into pf_s, as many as the conversion needs.

// 1 if the pf_n words at pf_w are all 0
int pf_none(unsigned *pf_w, int pf_n) {
    for (int pf_i = 0; pf_i < pf_n; pf_i++)
        if (pf_w[pf_i] != 0)
            return 0;
    return 1;
}

// more digits of the fraction behind the *pf_len digits in pf_s, nine at a time, until there are pf_n of them or the
// rest of the fraction is 0 (the digits behind it are all 0)
void pf_more(unsigned *pf_f, int pf_fw, char *pf_s, int *pf_len, int pf_n) {
    while (*pf_len < pf_n && !pf_none(pf_f, pf_fw)) {
        unsigned long long pf_carry = 0;
        for (int pf_i = 0; pf_i < pf_fw; pf_i++) {
            unsigned long long pf_p = (unsigned long long)pf_f[pf_i] * 1000000000 + pf_carry;
            pf_f[pf_i] = (unsigned)pf_p;
            pf_carry = pf_p >> 32;
        }
        unsigned pf_c = (unsigned)pf_carry;
        for (int pf_k = 8; pf_k >= 0; pf_k--) {
            pf_s[*pf_len + pf_k] = pf_c % 10;
            pf_c = pf_c / 10;
        }
        *pf_len = *pf_len + 9;
    }
}

// the first pf_c digits in pf_s rounded with those behind them (half to even); *pf_len becomes pf_c (or stays if it is
// less: the digits behind are 0). 1 if all were 9: then pf_s holds a 1 and pf_c zeros (one digit more in front)
int pf_round(char *pf_s, int *pf_len, unsigned *pf_f, int pf_fw, int pf_c) {
    pf_more(pf_f, pf_fw, pf_s, pf_len, pf_c + 1);
    if (pf_c >= *pf_len)
        return 0;
    int pf_next = pf_s[pf_c];
    int pf_rest = !pf_none(pf_f, pf_fw);
    for (int pf_i = pf_c + 1; pf_i < *pf_len && !pf_rest; pf_i++)
        if (pf_s[pf_i] != 0)
            pf_rest = 1;
    *pf_len = pf_c;
    if (pf_next < 5 || (pf_next == 5 && !pf_rest && (pf_c == 0 || (pf_s[pf_c - 1] & 1) == 0)))
        return 0;
    int pf_i = pf_c - 1;
    while (pf_i >= 0 && pf_s[pf_i] == 9) {
        pf_s[pf_i] = 0;
        pf_i--;
    }
    if (pf_i >= 0) {
        pf_s[pf_i]++;
        return 0;
    }
    pf_s[pf_c] = 0;
    pf_s[0] = 1;
    *pf_len = pf_c + 1;
    return 1;
}

// the index of the first digit in pf_s that is not 0, with more digits as needed; 0 for the value 0
int pf_first(char *pf_s, int *pf_len, unsigned *pf_f, int pf_fw) {
    int pf_i = 0;
    while (1) {
        if (pf_i >= *pf_len) {
            if (pf_none(pf_f, pf_fw))
                return 0;
            pf_more(pf_f, pf_fw, pf_s, pf_len, pf_i + 1);
        }
        if (pf_s[pf_i] != 0)
            return pf_i;
        pf_i++;
    }
}

// the field of a floating conversion: pf_front and pf_pre in front of the pf_n bytes at pf_t, pf_zeros zeros and the
// pf_k bytes at pf_suf (the exponent) behind them; the width with spaces, or with zeros behind the sign and 0x ('0')
void pf_ffield(int pf_front, const char *pf_pre, const char *pf_t, int pf_n, int pf_zeros, const char *pf_suf,
               int pf_k) {
    int pf_fill = pf_width - pf_n - pf_zeros - pf_k;
    if (pf_front != 0)
        pf_fill--;
    for (int pf_i = 0; pf_pre[pf_i] != 0; pf_i++)
        pf_fill--;
    if (!pf_left && !pf_zero)
        pf_pad(' ', pf_fill);
    if (pf_front != 0)
        pf_put(pf_front);
    pf_text(pf_pre);
    if (pf_zero && !pf_left)
        pf_pad('0', pf_fill);
    for (int pf_i = 0; pf_i < pf_n; pf_i++)
        pf_put(pf_t[pf_i]);
    pf_pad('0', pf_zeros);
    for (int pf_i = 0; pf_i < pf_k; pf_i++)
        pf_put(pf_suf[pf_i]);
    if (pf_left)
        pf_pad(' ', pf_fill);
}

// the exponent pf_e behind pf_letter ('e', 'p' ...) into pf_suf, with its sign and at least pf_min digits; its length
int pf_exponent(char *pf_suf, int pf_letter, int pf_e, int pf_min) {
    pf_suf[0] = pf_letter;
    pf_suf[1] = '+';
    if (pf_e < 0) {
        pf_suf[1] = '-';
        pf_e = -pf_e;
    }
    char pf_back[8];
    int pf_n = 0;
    while (pf_e != 0 || pf_n < pf_min) {
        pf_back[pf_n] = '0' + pf_e % 10;
        pf_e = pf_e / 10;
        pf_n++;
    }
    for (int pf_i = 0; pf_i < pf_n; pf_i++)
        pf_suf[2 + pf_i] = pf_back[pf_n - 1 - pf_i];
    return 2 + pf_n;
}

// %a and %A: 0x, the leading digit (1, 0 below the normal numbers and for 0), the 13 hex digits of the fraction (with no
// precision without the zeros at the end, else rounded half to even), p and the exponent of 2
void pf_hex_double(int pf_front, int pf_exp, unsigned long long pf_m, int pf_upper) {
    char *pf_hex = "0123456789abcdef";
    if (pf_upper)
        pf_hex = "0123456789ABCDEF";
    int pf_lead = 1;
    int pf_e = pf_exp - 1023;
    if (pf_exp == 0) {
        pf_lead = 0;
        pf_e = -1022;
        if (pf_m == 0)
            pf_e = 0;
    }
    char pf_dg[13];
    for (int pf_i = 0; pf_i < 13; pf_i++)
        pf_dg[pf_i] = (int)(pf_m >> (48 - 4 * pf_i)) & 15;
    int pf_nd = 13;
    if (pf_prec < 0) {
        while (pf_nd > 0 && pf_dg[pf_nd - 1] == 0)
            pf_nd--;
        pf_prec = pf_nd;
    } else if (pf_prec < 13) {
        int pf_next = pf_dg[pf_prec];
        int pf_rest = (pf_next & 7) != 0;
        for (int pf_i = pf_prec + 1; pf_i < 13; pf_i++)
            if (pf_dg[pf_i] != 0)
                pf_rest = 1;
        int pf_last = pf_lead;
        if (pf_prec > 0)
            pf_last = pf_dg[pf_prec - 1];
        if (pf_next >= 8 && (pf_rest || (pf_last & 1))) {
            int pf_i = pf_prec - 1;
            while (pf_i >= 0 && pf_dg[pf_i] == 15) {
                pf_dg[pf_i] = 0;
                pf_i--;
            }
            if (pf_i < 0)
                pf_lead++;
            else
                pf_dg[pf_i]++;
        }
        pf_nd = pf_prec;
    }
    char pf_t[16];
    int pf_n = 0;
    pf_t[pf_n++] = pf_hex[pf_lead];
    if (pf_prec > 0 || pf_alt)
        pf_t[pf_n++] = '.';
    for (int pf_i = 0; pf_i < pf_nd; pf_i++)
        pf_t[pf_n++] = pf_hex[(int)pf_dg[pf_i]];
    char pf_suf[8];
    int pf_k = pf_exponent(pf_suf, pf_upper ? 'P' : 'p', pf_e, 1);
    pf_ffield(pf_front, pf_upper ? "0X" : "0x", pf_t, pf_n, pf_prec - pf_nd, pf_suf, pf_k);
}

// a double (its bits) with the conversion pf_conv: f F e E g G a A. Later, with double in cBelle, pf_format passes
// va_arg(pf_ap, double) here as its bits
void pf_double(unsigned long long pf_bits, int pf_conv) {
    int pf_upper = pf_conv == 'F' || pf_conv == 'E' || pf_conv == 'G' || pf_conv == 'A';
    int pf_front = pf_sign;
    if ((pf_bits >> 63) != 0)
        pf_front = '-';
    int pf_exp = (int)(pf_bits >> 52) & 2047;
    unsigned long long pf_m = pf_bits & 0xFFFFFFFFFFFFFULL;
    if (pf_exp == 2047) {                // inf and nan: without zeros in front
        pf_zero = 0;
        char *pf_word = "inf";
        if (pf_m != 0)
            pf_word = "nan";
        if (pf_upper) {
            pf_word = "INF";
            if (pf_m != 0)
                pf_word = "NAN";
        }
        pf_ffield(pf_front, "", pf_word, 3, 0, "", 0);
        return;
    }
    if (pf_conv == 'a' || pf_conv == 'A') {
        pf_hex_double(pf_front, pf_exp, pf_m, pf_upper);
        return;
    }
    int pf_e2 = -1074;                   // the value is pf_m * 2^pf_e2
    if (pf_exp != 0) {
        pf_e2 = pf_exp - 1075;
        pf_m = pf_m | 0x10000000000000ULL;
    }
    unsigned pf_w[36];                   // the integer part
    unsigned pf_f[36];                   // the fraction, times 2^(32 * pf_fw)
    for (int pf_i = 0; pf_i < 36; pf_i++) {
        pf_w[pf_i] = 0;
        pf_f[pf_i] = 0;
    }
    int pf_iw = 0;
    int pf_fw = 0;
    if (pf_e2 >= 0) {
        int pf_at = pf_e2 >> 5;
        int pf_sh = pf_e2 & 31;
        pf_w[pf_at] = (unsigned)(pf_m << pf_sh);
        pf_w[pf_at + 1] = (unsigned)(pf_m >> (32 - pf_sh));
        if (pf_sh != 0)
            pf_w[pf_at + 2] = (unsigned)(pf_m >> (64 - pf_sh));
        pf_iw = pf_at + 3;
    } else {
        int pf_k = -pf_e2;               // bits behind the point
        unsigned long long pf_ip = 0;
        unsigned long long pf_fp = pf_m;
        if (pf_k < 64) {
            pf_ip = pf_m >> pf_k;
            pf_fp = pf_m & ((1ULL << pf_k) - 1);
        }
        pf_w[0] = (unsigned)pf_ip;
        pf_w[1] = (unsigned)(pf_ip >> 32);
        pf_iw = 2;
        pf_fw = (pf_k + 31) >> 5;
        int pf_sh = pf_fw * 32 - pf_k;
        pf_f[0] = (unsigned)(pf_fp << pf_sh);
        pf_f[1] = (unsigned)(pf_fp >> (32 - pf_sh));
        if (pf_sh != 0)
            pf_f[2] = (unsigned)(pf_fp >> (64 - pf_sh));
    }
    char pf_s[1200];                     // the digits, those of the integer part first
    int pf_len = 0;
    unsigned pf_ch[40];                  // the integer part in pieces of nine digits, the lowest first
    int pf_nc = 0;
    while (pf_iw > 0 && pf_w[pf_iw - 1] == 0)
        pf_iw--;
    while (pf_iw > 0) {
        unsigned long long pf_r = 0;
        for (int pf_i = pf_iw - 1; pf_i >= 0; pf_i--) {
            pf_r = (pf_r << 32) | pf_w[pf_i];
            pf_w[pf_i] = (unsigned)(pf_r / 1000000000);
            pf_r = pf_r % 1000000000;
        }
        pf_ch[pf_nc++] = (unsigned)pf_r;
        while (pf_iw > 0 && pf_w[pf_iw - 1] == 0)
            pf_iw--;
    }
    if (pf_nc == 0)
        pf_s[pf_len++] = 0;
    for (int pf_i = pf_nc - 1; pf_i >= 0; pf_i--) {
        unsigned pf_c = pf_ch[pf_i];
        char pf_nine[9];
        for (int pf_k = 8; pf_k >= 0; pf_k--) {
            pf_nine[pf_k] = pf_c % 10;
            pf_c = pf_c / 10;
        }
        int pf_k = 0;
        if (pf_i == pf_nc - 1)
            while (pf_k < 8 && pf_nine[pf_k] == 0)
                pf_k++;
        while (pf_k < 9)
            pf_s[pf_len++] = pf_nine[pf_k++];
    }
    int pf_nint = pf_len;                // digits in front of the point
    int pf_p = pf_prec;
    if (pf_p < 0)
        pf_p = 6;
    int pf_style = 'f';                  // 'f' or 'e'
    int pf_strip = 0;                    // %g without '#': no zeros at the end of the fraction
    int pf_x = 0;                        // the exponent of 10 of %e
    if (pf_conv == 'f' || pf_conv == 'F')
        pf_nint = pf_nint + pf_round(pf_s, &pf_len, pf_f, pf_fw, pf_nint + pf_p);
    else {
        int pf_sig = pf_p + 1;           // %e: the significant digits
        if (pf_conv == 'g' || pf_conv == 'G') {
            if (pf_p == 0)
                pf_p = 1;
            pf_sig = pf_p;
        }
        int pf_z = pf_first(pf_s, &pf_len, pf_f, pf_fw);
        int pf_x0 = pf_nint - 1 - pf_z;  // the exponent before rounding
        pf_nint = pf_nint + pf_round(pf_s, &pf_len, pf_f, pf_fw, pf_z + pf_sig);
        pf_z = 0;
        while (pf_z < pf_len && pf_s[pf_z] == 0)
            pf_z++;
        if (pf_z == pf_len)
            pf_z = pf_nint - 1;          // the value 0: exponent 0
        pf_x = pf_nint - 1 - pf_z;
        pf_style = 'e';
        if (pf_conv == 'g' || pf_conv == 'G') {
            pf_strip = !pf_alt;
            if (pf_x < pf_p && pf_x >= -4) {
                pf_style = 'f';
                pf_p = pf_p - 1 - pf_x;
            } else if (pf_x0 < pf_p && pf_x0 >= -4)
                pf_p = 0;                // %#g that rounds up out of %f (999999.9: 1.e+06), as glibc writes it
            else
                pf_p = pf_p - 1;
        }
        if (pf_style == 'e') {           // the digits from the first one on, the point behind it
            for (int pf_i = 0; pf_i + pf_z < pf_len; pf_i++)
                pf_s[pf_i] = pf_s[pf_i + pf_z];
            pf_len = pf_len - pf_z;
            pf_nint = 1;
        }
    }
    char pf_t[1240];                     // the text: the digits in front of the point, the point, those behind it
    int pf_n = 0;
    for (int pf_i = 0; pf_i < pf_nint; pf_i++)
        pf_t[pf_n++] = '0' + pf_s[pf_i];
    if (pf_p > 0 || pf_alt)
        pf_t[pf_n++] = '.';
    int pf_zeros = 0;                    // the digits behind pf_len are 0
    for (int pf_i = pf_nint; pf_i < pf_nint + pf_p; pf_i++) {
        if (pf_i < pf_len)
            pf_t[pf_n++] = '0' + pf_s[pf_i];
        else
            pf_zeros++;
    }
    if (pf_strip && pf_p > 0) {
        pf_zeros = 0;
        while (pf_t[pf_n - 1] == '0')
            pf_n--;
        if (pf_t[pf_n - 1] == '.')
            pf_n--;
    }
    char pf_suf[8];
    int pf_k = 0;
    if (pf_style == 'e')
        pf_k = pf_exponent(pf_suf, pf_upper ? 'E' : 'e', pf_x, 2);
    pf_ffield(pf_front, "", pf_t, pf_n, pf_zeros, pf_suf, pf_k);
}
#endif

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
#if defined(__LP64__)
            // %ld: a long has 64 bits on Linux and macOS of 64 bits (only a program with them has a long)
            if (__cbelle_wide)
                pf_size = 8;
#endif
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
#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
            // %lld: only in a program with long long (cbelle leaves the block out of the others, and pf_digits64
            // where only it and %llu call it)
            if (__cbelle_wide) {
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
#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
            if (__cbelle_wide) {
                if (pf_size == 8) {
                    unsigned long long pf_x = va_arg(pf_ap, unsigned long long);
                    int pf_n64 = pf_digits64(pf_x, (unsigned long long)pf_base_of(pf_c), pf_c == 'X', pf_d);
                    pf_unsigned(pf_c, pf_x == 0, pf_d, pf_n64);
                    continue;
                }
            }
#endif
            unsigned pf_x = va_arg(pf_ap, unsigned);
            if (pf_size == 1)
                pf_x = pf_x & 255;
            else if (pf_size == 2)
                pf_x = pf_x & 65535;
            pf_unsigned(pf_c, pf_x == 0, pf_d, pf_digits(pf_x, pf_base_of(pf_c), pf_c == 'X', pf_d));
        } else {
#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
            // %f %F %e %E %g %G %a %A: a double behind ... travels as a long long does (its bits). Only in a program
            // with floating point: cbelle leaves the block out of the others, and pf_double and what only it calls.
            // %Lf: a long double is a double in cBelle (as in Microsoft C)
            if (__cbelle_float) {
                if (pf_c == 'L' && *pf_f != 0) {
                    pf_c = *pf_f;
                    pf_f++;
                }
                if (pf_c == 'f' || pf_c == 'F' || pf_c == 'e' || pf_c == 'E' || pf_c == 'g' || pf_c == 'G' ||
                    pf_c == 'a' || pf_c == 'A') {
                    pf_double(va_arg(pf_ap, unsigned long long), pf_c);
                    continue;
                }
            }
#endif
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
