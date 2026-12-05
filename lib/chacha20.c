// ChaCha20, Poly1305 and the AEAD ChaCha20-Poly1305 (RFC 8439) in C, for every board and for Windows: include
// "chacha20.c". The cipher of TLS_CHACHA20_POLY1305_SHA256 of TLS 1.3.
//
//   chacha20_block(key, counter, nonce, out)      the 64 bytes of key stream of the block counter (key 32 bytes,
//                                                  nonce 12 bytes, counter an unsigned)
//   chacha20_xor(key, counter, nonce, data, n)     the n bytes at data XOR the key stream from block counter on (to
//                                                  encrypt and to decrypt: the same)
//   poly1305(key, data, n, tag)                    the 16 bytes of the code of data with the one-time key (32 bytes)
//   poly1305_start(key), poly1305_add(data, n), poly1305_end(tag)     the same in steps
//   aead_seal(key, nonce, aad, an, data, n, tag)   data encrypted in place, the tag (16 bytes) over aad and data
//   aead_open(key, nonce, aad, an, data, n, tag)   the tag checked: 1 and data decrypted in place, or 0 (data left)
//
// ChaCha20: 16 words (4 constants, the key, the counter, the nonce) mixed by 20 rounds of additions, XORs and
// rotations, then added to themselves. Poly1305: the message in blocks of 16 bytes and a 1 above them, each added to
// h, h times r, all modulo p = 2^130 - 5; at the end h + s. cBelle has no 64-bit type: the numbers are 10 limbs of
// 13 bits (130 bits), a product of two limbs has at most 30 bits, and the sum of ten of them is split into its lower
// 13 bits and the rest right away (lo, hi), so nothing overflows 32 bits. A limb above limb 9 has the weight 2^130,
// which is 5 modulo p: it comes back to limb 0 times 5.
//
// The names of this file begin with chacha_, poly_ and aead_ (the local ones with ch_, po_ and ae_): in cBelle a local
// name may not be the name of a global one of the program.

unsigned chacha_s[16];  // the 16 words of the block
unsigned chacha_x[16];  // the same while the rounds mix them
char chacha_ks[64];  // a block of key stream
unsigned poly_r[10];  // r (clamped) in limbs of 13 bits
unsigned poly_r5[10];  // 5 * r: the limbs that wrap around
unsigned poly_h[10];  // the sum h
unsigned poly_t[10];  // the product while it is made
unsigned poly_m[10];  // a block in limbs
char poly_s[16];  // s, added at the end
char poly_buf[20];  // the block being filled (16 bytes, the 1 above, zeros for the reading)
int poly_fill = 0;
char aead_zeros[16];
char aead_lengths[16];
char aead_tag[16];

// ---------- ChaCha20 ----------

// 4 bytes at p as a word, little-endian
unsigned chacha_get32(char *ch_p) {
    return (unsigned)ch_p[0] | ((unsigned)ch_p[1] << 8) | ((unsigned)ch_p[2] << 16) | ((unsigned)ch_p[3] << 24);
}

// the quarter round on the words a, b, c, d of chacha_x: a += b, d ^= a, d <<<= 16; c += d, b ^= c, b <<<= 12;
// a += b, d ^= a, d <<<= 8; c += d, b ^= c, b <<<= 7
void chacha_quarter(int ch_a, int ch_b, int ch_c, int ch_d) {
    chacha_x[ch_a] += chacha_x[ch_b];
    unsigned ch_v = chacha_x[ch_d] ^ chacha_x[ch_a];
    chacha_x[ch_d] = (ch_v << 16) | (ch_v >> 16);
    chacha_x[ch_c] += chacha_x[ch_d];
    ch_v = chacha_x[ch_b] ^ chacha_x[ch_c];
    chacha_x[ch_b] = (ch_v << 12) | (ch_v >> 20);
    chacha_x[ch_a] += chacha_x[ch_b];
    ch_v = chacha_x[ch_d] ^ chacha_x[ch_a];
    chacha_x[ch_d] = (ch_v << 8) | (ch_v >> 24);
    chacha_x[ch_c] += chacha_x[ch_d];
    ch_v = chacha_x[ch_b] ^ chacha_x[ch_c];
    chacha_x[ch_b] = (ch_v << 7) | (ch_v >> 25);
}

void chacha20_block(char *ch_key, unsigned ch_counter, char *ch_nonce, char *ch_out) {
    // "expand 32-byte k"
    chacha_s[0] = 0x61707865;
    chacha_s[1] = 0x3320646E;
    chacha_s[2] = 0x79622D32;
    chacha_s[3] = 0x6B206574;
    int ch_i = 0;
    for (ch_i = 0; ch_i < 8; ch_i++)
        chacha_s[4 + ch_i] = chacha_get32(ch_key + 4 * ch_i);
    chacha_s[12] = ch_counter;
    for (ch_i = 0; ch_i < 3; ch_i++)
        chacha_s[13 + ch_i] = chacha_get32(ch_nonce + 4 * ch_i);
    for (ch_i = 0; ch_i < 16; ch_i++)
        chacha_x[ch_i] = chacha_s[ch_i];
    // 10 double rounds: the columns, then the diagonals
    for (ch_i = 0; ch_i < 10; ch_i++) {
        chacha_quarter(0, 4, 8, 12);
        chacha_quarter(1, 5, 9, 13);
        chacha_quarter(2, 6, 10, 14);
        chacha_quarter(3, 7, 11, 15);
        chacha_quarter(0, 5, 10, 15);
        chacha_quarter(1, 6, 11, 12);
        chacha_quarter(2, 7, 8, 13);
        chacha_quarter(3, 4, 9, 14);
    }
    for (ch_i = 0; ch_i < 16; ch_i++) {
        unsigned ch_v = chacha_x[ch_i] + chacha_s[ch_i];
        ch_out[4 * ch_i] = (int)ch_v & 0xFF;
        ch_out[4 * ch_i + 1] = (int)(ch_v >> 8) & 0xFF;
        ch_out[4 * ch_i + 2] = (int)(ch_v >> 16) & 0xFF;
        ch_out[4 * ch_i + 3] = (int)(ch_v >> 24);
    }
}

void chacha20_xor(char *ch_key, unsigned ch_counter, char *ch_nonce, char *ch_data, int ch_n) {
    int ch_done = 0;
    while (ch_done < ch_n) {
        chacha20_block(ch_key, ch_counter, ch_nonce, chacha_ks);
        int ch_k = ch_n - ch_done;
        if (ch_k > 64)
            ch_k = 64;
        for (int ch_i = 0; ch_i < ch_k; ch_i++)
            ch_data[ch_done + ch_i] = ch_data[ch_done + ch_i] ^ chacha_ks[ch_i];
        ch_done += ch_k;
        ch_counter++;
    }
}

// ---------- Poly1305 ----------

// the 130 bits of the 17 bytes at p (little-endian; 3 more bytes for the reading) into the limbs poly_m
void poly_split(char *po_p) {
    for (int po_i = 0; po_i < 10; po_i++) {
        int po_bit = 13 * po_i;
        char *po_q = po_p + (po_bit >> 3);
        unsigned po_v = (unsigned)po_q[0] | ((unsigned)po_q[1] << 8) | ((unsigned)po_q[2] << 16);
        poly_m[po_i] = (po_v >> (po_bit & 7)) & 0x1FFF;
    }
}

// the carries of h up the limbs, the one above limb 9 times 5 into limb 0, and on once more to limb 1
void poly_carry() {
    for (int po_i = 0; po_i < 9; po_i++) {
        poly_h[po_i + 1] += poly_h[po_i] >> 13;
        poly_h[po_i] &= 0x1FFF;
    }
    poly_h[0] += (poly_h[9] >> 13) * 5;
    poly_h[9] &= 0x1FFF;
    poly_h[1] += poly_h[0] >> 13;
    poly_h[0] &= 0x1FFF;
}

// h = (h + the block of the 17 bytes at p) * r modulo p
void poly_block(char *po_p) {
    poly_split(po_p);
    int po_i = 0;
    for (po_i = 0; po_i < 10; po_i++)
        poly_h[po_i] += poly_m[po_i];
    unsigned po_carry = 0;
    for (po_i = 0; po_i < 10; po_i++) {
        // limb i of the product: h[j] * r[i - j], and h[j] * 5 * r[i + 10 - j] for the ones that wrap around
        unsigned po_lo = po_carry;
        unsigned po_hi = 0;
        for (int po_j = 0; po_j < 10; po_j++) {
            unsigned po_x = 0;
            if (po_j <= po_i)
                po_x = poly_h[po_j] * poly_r[po_i - po_j];
            else
                po_x = poly_h[po_j] * poly_r5[po_i + 10 - po_j];
            po_lo += po_x & 0x1FFF;
            po_hi += po_x >> 13;
        }
        poly_t[po_i] = po_lo & 0x1FFF;
        po_carry = (po_lo >> 13) + po_hi;
    }
    for (po_i = 0; po_i < 10; po_i++)
        poly_h[po_i] = poly_t[po_i];
    poly_h[0] += po_carry * 5;
    poly_carry();
}

void poly1305_start(char *po_key) {
    // r: the first 16 bytes, clamped (the top 4 bits of bytes 3, 7, 11, 15 and the low 2 bits of 4, 8, 12 cleared)
    int po_i = 0;
    for (po_i = 0; po_i < 16; po_i++)
        poly_buf[po_i] = po_key[po_i];
    for (po_i = 16; po_i < 20; po_i++)
        poly_buf[po_i] = 0;
    poly_buf[3] &= 15;
    poly_buf[7] &= 15;
    poly_buf[11] &= 15;
    poly_buf[15] &= 15;
    poly_buf[4] &= 252;
    poly_buf[8] &= 252;
    poly_buf[12] &= 252;
    poly_split(poly_buf);
    for (po_i = 0; po_i < 10; po_i++) {
        poly_r[po_i] = poly_m[po_i];
        poly_r5[po_i] = poly_m[po_i] * 5;
        poly_h[po_i] = 0;
    }
    for (po_i = 0; po_i < 16; po_i++)
        poly_s[po_i] = po_key[16 + po_i];
    poly_fill = 0;
}

void poly1305_add(char *po_data, int po_n) {
    for (int po_i = 0; po_i < po_n; po_i++) {
        poly_buf[poly_fill] = po_data[po_i];
        poly_fill++;
        if (poly_fill == 16) {
            // a whole block: the 1 above its 128 bits
            poly_buf[16] = 1;
            poly_block(poly_buf);
            poly_fill = 0;
        }
    }
}

void poly1305_end(char *po_tag) {
    // the last block, shorter: its bytes, then the 1, then zeros
    int po_i = 0;
    if (poly_fill > 0) {
        poly_buf[poly_fill] = 1;
        for (po_i = poly_fill + 1; po_i < 20; po_i++)
            poly_buf[po_i] = 0;
        poly_block(poly_buf);
    }
    // each limb down to 13 bits (poly_carry may leave limb 1 a little above)
    int po_more = 1;
    while (po_more) {
        poly_carry();
        po_more = 0;
        for (po_i = 0; po_i < 10; po_i++) {
            if (poly_h[po_i] > 0x1FFF)
                po_more = 1;
        }
    }
    // h is below 2^130 now, below 2 p: h - p (= h + 5 - 2^130) when that is not negative
    for (po_i = 0; po_i < 10; po_i++)
        poly_t[po_i] = poly_h[po_i];
    poly_t[0] += 5;
    for (po_i = 0; po_i < 9; po_i++) {
        poly_t[po_i + 1] += poly_t[po_i] >> 13;
        poly_t[po_i] &= 0x1FFF;
    }
    if (poly_t[9] >> 13 != 0) {
        poly_t[9] &= 0x1FFF;
        for (po_i = 0; po_i < 10; po_i++)
            poly_h[po_i] = poly_t[po_i];
    }
    // the lower 128 bits of h as 16 bytes, little-endian, + s (modulo 2^128)
    unsigned po_acc = 0;
    int po_bits = 0;
    int po_k = 0;
    int po_carry = 0;
    for (po_i = 0; po_i < 10; po_i++) {
        po_acc |= poly_h[po_i] << po_bits;
        po_bits += 13;
        while (po_bits >= 8 && po_k < 16) {
            int po_v = ((int)po_acc & 0xFF) + poly_s[po_k] + po_carry;
            po_tag[po_k] = po_v & 0xFF;
            po_carry = po_v >> 8;
            po_k++;
            po_acc = po_acc >> 8;
            po_bits -= 8;
        }
    }
}

void poly1305(char *po_key, char *po_data, int po_n, char *po_tag) {
    poly1305_start(po_key);
    poly1305_add(po_data, po_n);
    poly1305_end(po_tag);
}

// ---------- AEAD ----------

// the tag of RFC 8439 2.8: the one-time key is the first 32 bytes of block 0; Poly1305 over aad, zeros up to 16, the
// cipher text, zeros up to 16, the two lengths (8 bytes each, little-endian)
void aead_mac(char *ae_key, char *ae_nonce, char *ae_aad, int ae_an, char *ae_data, int ae_n, char *ae_tag) {
    chacha20_block(ae_key, 0, ae_nonce, chacha_ks);
    poly1305_start(chacha_ks);
    poly1305_add(ae_aad, ae_an);
    poly1305_add(aead_zeros, (16 - ae_an % 16) % 16);
    poly1305_add(ae_data, ae_n);
    poly1305_add(aead_zeros, (16 - ae_n % 16) % 16);
    int ae_i = 0;
    for (ae_i = 0; ae_i < 16; ae_i++)
        aead_lengths[ae_i] = 0;
    for (ae_i = 0; ae_i < 4; ae_i++) {
        aead_lengths[ae_i] = (ae_an >> 8 * ae_i) & 0xFF;
        aead_lengths[8 + ae_i] = (ae_n >> 8 * ae_i) & 0xFF;
    }
    poly1305_add(aead_lengths, 16);
    poly1305_end(ae_tag);
}

void aead_seal(char *ae_key, char *ae_nonce, char *ae_aad, int ae_an, char *ae_data, int ae_n, char *ae_tag) {
    chacha20_xor(ae_key, 1, ae_nonce, ae_data, ae_n);
    aead_mac(ae_key, ae_nonce, ae_aad, ae_an, ae_data, ae_n, ae_tag);
}

int aead_open(char *ae_key, char *ae_nonce, char *ae_aad, int ae_an, char *ae_data, int ae_n, char *ae_tag) {
    aead_mac(ae_key, ae_nonce, ae_aad, ae_an, ae_data, ae_n, aead_tag);
    // all 16 bytes compared (not stopping at the first difference)
    int ae_diff = 0;
    for (int ae_i = 0; ae_i < 16; ae_i++)
        ae_diff |= aead_tag[ae_i] ^ ae_tag[ae_i];
    if (ae_diff != 0)
        return 0;
    chacha20_xor(ae_key, 1, ae_nonce, ae_data, ae_n);
    return 1;
}
