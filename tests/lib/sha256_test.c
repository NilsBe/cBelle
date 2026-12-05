// The tests of lib\sha256.c: SHA-256 with the values of FIPS 180 (also a million times "a", in pieces of 1000), in
// pieces of odd sizes and with sha256_copy; HMAC-SHA-256 with the cases 1-4, 6 and 7 of RFC 4231; HKDF with the cases
// 1-3 of RFC 5869; HKDF-Expand-Label with the early secret and "derived" of TLS 1.3 (RFC 8448). The expected values
// are also those of hashlib and hmac of Python. check.cmd runs it on Windows; on a board: upload it and type "run
// sha256_test" in the console (the million bytes take some seconds there).
// output: sha256 hmac hkdf: 22 of 22 ok
#include "console.c"
#include "sha256.c"

char digest[256];
char key[200];
char data[1000];
char salt[100];
char info[100];
char prk[32];
int passed = 0;
int checked = 0;

// the hex digit of v (0 .. 15)
int hex_digit(int v) {
    if (v < 10)
        return '0' + v;
    return 'a' + v - 10;
}

// the n bytes at got the same as the hex text want? Counted; a line with both when not
void check(const char *name, char *got, int n, const char *want) {
    checked++;
    int ok = 1;
    int i = 0;
    for (i = 0; i < n; i++) {
        if (want[2 * i] != hex_digit(got[i] >> 4) || want[2 * i + 1] != hex_digit(got[i] & 15))
            ok = 0;
    }
    if (want[2 * n] != 0)
        ok = 0;
    if (ok) {
        passed++;
        return;
    }
    print("FAIL ");
    print(name);
    print(": ");
    for (i = 0; i < n; i++) {
        put_char(hex_digit(got[i] >> 4));
        put_char(hex_digit(got[i] & 15));
    }
    print(" expected ");
    println(want);
}

// n bytes v at p
void fill(char *p, int v, int n) {
    for (int i = 0; i < n; i++)
        p[i] = v;
}

// n bytes first, first + 1, ... at p
void count_up(char *p, int first, int n) {
    for (int i = 0; i < n; i++)
        p[i] = first + i;
}

int text_length(const char *s) {
    int n = 0;
    while (s[n] != 0)
        n++;
    return n;
}

void test_sha() {
    sha256("", 0, digest);
    check("sha empty", digest, 32, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    sha256("abc", 3, digest);
    check("sha abc", digest, 32, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    const char *s = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    sha256(s, text_length(s), digest);
    check("sha 448 bits", digest, 32, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    s = "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmno"
        "ijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu";
    sha256(s, text_length(s), digest);
    check("sha 896 bits", digest, 32, "cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1");
    fill(data, 'a', 1000);
    sha256_start(0);
    int i = 0;
    for (i = 0; i < 1000; i++)
        sha256_add(0, data, 1000);
    sha256_end(0, digest);
    check("sha million a", digest, 32, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    // 300 bytes in pieces of 1, 62, 1, 64, 100 and 72 bytes
    for (i = 0; i < 300; i++)
        data[i] = (i * 7) & 255;
    sha256_start(1);
    sha256_add(1, data, 1);
    sha256_add(1, data + 1, 62);
    sha256_add(1, data + 63, 1);
    sha256_add(1, data + 64, 64);
    sha256_add(1, data + 128, 100);
    sha256_add(1, data + 228, 72);
    sha256_end(1, digest);
    check("sha in pieces", digest, 32, "9a76b8af8f16f19d60de2b3999c22f9d10be4395c90ea3bfc5eb6cd6254243af");
    // "abc" in context 0, copied into 1; "def" only in 0
    sha256_start(0);
    sha256_add(0, "abc", 3);
    sha256_copy(1, 0);
    sha256_add(0, "def", 3);
    sha256_end(0, digest);
    check("sha copy: abcdef", digest, 32, "bef57ec7f53a6d40beb640a780a639c83bc29ac8a9816f1fc6c5c6dcd93c4721");
    sha256_end(1, digest);
    check("sha copy: abc", digest, 32, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

void test_hmac() {
    fill(key, 0x0B, 20);
    hmac_sha256(key, 20, "Hi There", 8, digest);
    check("hmac 4231 case 1", digest, 32, "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
    const char *s = "what do ya want for nothing?";
    hmac_sha256("Jefe", 4, s, text_length(s), digest);
    check("hmac 4231 case 2", digest, 32, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
    fill(key, 0xAA, 20);
    fill(data, 0xDD, 50);
    hmac_sha256(key, 20, data, 50, digest);
    check("hmac 4231 case 3", digest, 32, "773ea91e36800e46854db8ebd09181a72959098b3ef8c122d9635514ced565fe");
    count_up(key, 1, 25);
    fill(data, 0xCD, 50);
    hmac_sha256(key, 25, data, 50, digest);
    check("hmac 4231 case 4", digest, 32, "82558a389a443c0ea4cc819899f2083a85f0faa3e578f8077a2e3ff46729665b");
    // a key of 131 bytes: longer than a block, hashed first
    fill(key, 0xAA, 131);
    s = "Test Using Larger Than Block-Size Key - Hash Key First";
    hmac_sha256(key, 131, s, text_length(s), digest);
    check("hmac 4231 case 6", digest, 32, "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54");
    s = "This is a test using a larger than block-size key and a larger "
        "than block-size data. The key needs to be hashed before being "
        "used by the HMAC algorithm.";
    hmac_sha256(key, 131, s, text_length(s), digest);
    check("hmac 4231 case 7", digest, 32, "9b09ffa71b942fcb27635fbcd5b0e944bfdc63644f0713938a7f51535c3a35e2");
}

void test_hkdf() {
    // RFC 5869 A.1: IKM 22 x 0x0B, salt 0x00 .. 0x0C, info 0xF0 .. 0xF9, 42 bytes
    fill(key, 0x0B, 22);
    count_up(salt, 0, 13);
    count_up(info, 0xF0, 10);
    hkdf_extract(salt, 13, key, 22, prk);
    check("hkdf 5869 case 1 prk", prk, 32, "077709362c2e32df0ddc3f0dc47bba6390b6c73bb50f9c3122ec844ad7c2b3e5");
    hkdf_expand(prk, info, 10, digest, 42);
    check("hkdf 5869 case 1 okm", digest, 42,
          "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf"
          "34007208d5b887185865");
    // A.2: IKM 0x00 .. 0x4F, salt 0x60 .. 0xAF, info 0xB0 .. 0xFF, 82 bytes
    count_up(key, 0, 80);
    count_up(salt, 0x60, 80);
    count_up(info, 0xB0, 80);
    hkdf_extract(salt, 80, key, 80, prk);
    check("hkdf 5869 case 2 prk", prk, 32, "06a6b88c5853361a06104c9ceb35b45cef760014904671014a193f40c15fc244");
    hkdf_expand(prk, info, 80, digest, 82);
    check("hkdf 5869 case 2 okm", digest, 82,
          "b11e398dc80327a1c8e7f78c596a49344f012eda2d4efad8a050cc4c19afa97c"
          "59045a99cac7827271cb41c65e590e09da3275600c2f09b8367793a9aca3db71"
          "cc30c58179ec3e87c14c01d5c1f3434f1d87");
    // A.3: no salt, no info
    fill(key, 0x0B, 22);
    hkdf_extract(salt, 0, key, 22, prk);
    check("hkdf 5869 case 3 prk", prk, 32, "19ef24a32c717b167f33a91d6f648bdf96596776afdb6377ac434c1c293ccb04");
    hkdf_expand(prk, info, 0, digest, 42);
    check("hkdf 5869 case 3 okm", digest, 42,
          "8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d"
          "9d201395faa4b61a96c8");
    // TLS 1.3: early secret = HKDF-Extract(0, 32 zeros), then Derive-Secret(., "derived", "") with the hash of nothing
    fill(key, 0, 32);
    hkdf_extract(salt, 0, key, 32, prk);
    check("tls early secret", prk, 32, "33ad0a1c607ec03b09e6cd9893680ce210adf300aa1f2660e1b22e10f170f92a");
    sha256("", 0, data);
    hkdf_expand_label(prk, "derived", data, 32, digest, 32);
    check("tls derived", digest, 32, "6f2615a108c702c5678f54fc9dbab69716c076189c48250cebeac3576c3611ba");
}

int main() {
    test_sha();
    test_hmac();
    test_hkdf();
    print("sha256 hmac hkdf: ");
    print_int(passed);
    print(" of ");
    print_int(checked);
    println(" ok");
    return 0;
}
