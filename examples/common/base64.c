// Base64: three bytes become four characters of 64 (A-Z, a-z, 0-9, + and /), six bits each; "=" fills up the last
// group. It is how mail and the web carry bytes in text. A text is encoded and decoded again.
// expect-output: encoded: SGVsbG8sIGNCZWxsZSEgT25lIGZpbGUsIGZvdXJ0ZWVuIHRhcmdldHMu
// expect-output: decoded: Hello, cBelle! One file, fourteen targets.
// expect-output: 42 bytes, 56 characters, back 42 bytes
#include "console.c"

char encoded[256];
char decoded[256];

// the character for the six bits v
int code_char(int v) {
    if (v < 26)
        return 'A' + v;
    if (v < 52)
        return 'a' + v - 26;
    if (v < 62)
        return '0' + v - 52;
    if (v == 62)
        return '+';
    return '/';
}

// the six bits of character c, -1 for "=" or another one
int code_value(int c) {
    if (c >= 'A' && c <= 'Z')
        return c - 'A';
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 26;
    if (c >= '0' && c <= '9')
        return c - '0' + 52;
    if (c == '+')
        return 62;
    if (c == '/')
        return 63;
    return -1;
}

// the n bytes at in as base64 into encoded; its length
int encode(const char *in, int n) {
    int o = 0;
    for (int i = 0; i < n; i += 3) {
        int b0 = in[i], b1 = 0, b2 = 0;
        if (i + 1 < n)
            b1 = in[i + 1];
        if (i + 2 < n)
            b2 = in[i + 2];
        int v = (b0 << 16) | (b1 << 8) | b2;
        encoded[o] = code_char((v >> 18) & 63);
        encoded[o + 1] = code_char((v >> 12) & 63);
        encoded[o + 2] = '=';
        encoded[o + 3] = '=';
        if (i + 1 < n)
            encoded[o + 2] = code_char((v >> 6) & 63);
        if (i + 2 < n)
            encoded[o + 3] = code_char(v & 63);
        o += 4;
    }
    encoded[o] = 0;
    return o;
}

// the base64 text in of n characters back into bytes in decoded; their number
int decode(char *in, int n) {
    int o = 0;
    for (int i = 0; i + 3 < n; i += 4) {
        int v = 0, got = 0;
        for (int k = 0; k < 4; k++) {
            int s = code_value(in[i + k]);
            if (s >= 0)
                got++;
            else
                s = 0;
            v = (v << 6) | s;
        }
        decoded[o] = (v >> 16) & 255;
        o++;
        if (got > 2) {
            decoded[o] = (v >> 8) & 255;
            o++;
        }
        if (got > 3) {
            decoded[o] = v & 255;
            o++;
        }
    }
    decoded[o] = 0;
    return o;
}

int length(const char *s) {
    int n = 0;
    while (s[n] != 0)
        n++;
    return n;
}

int main() {
    const char *text = "Hello, cBelle! One file, fourteen targets.";
    int n = encode(text, length(text));
    print("encoded: ");
    println(encoded);
    int m = decode(encoded, n);
    print("decoded: ");
    println(decoded);
    print_int(length(text));
    print(" bytes, ");
    print_int(n);
    print(" characters, back ");
    print_int(m);
    println(" bytes");
    return 0;
}
