// The tests of lib\x25519.c: the vectors of RFC 7748 5.2 (and one round of its iteration), the keys of Alice and
// Bob of 6.1 and their shared secret, edge cases of u (0, 1, p - 1, p and above, the top bit set) and random ones.
// The expected values are those of the Python code of RFC 7748, checked against the Python package cryptography.
// check.cmd runs it on Windows; on a board: upload it and type "run x25519_test" in the console.
// output: x25519: 20 of 20 ok
#include "console.c"
#include "x25519.c"

char scalar[32];
char point[32];
char want[32];
char got[32];
int passed = 0;
int checked = 0;

int hex_value(int c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    return c - 'a' + 10;
}

// the hex text s as bytes at p: their number
int from_hex(const char *s, char *p) {
    int n = 0;
    while (s[2 * n] != 0) {
        p[n] = hex_value(s[2 * n]) * 16 + hex_value(s[2 * n + 1]);
        n++;
    }
    return n;
}

int same_bytes(char *a, char *b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i])
            return 0;
    }
    return 1;
}

// a check counted; a line when it failed
void result(const char *name, int ok) {
    checked++;
    if (ok) {
        passed++;
        return;
    }
    print("FAIL ");
    println(name);
}

void x_case(const char *name, const char *k, const char *u, const char *w) {
    from_hex(k, scalar);
    from_hex(u, point);
    from_hex(w, want);
    x25519(got, scalar, point);
    result(name, same_bytes(got, want, 32));
}

void base_case(const char *name, const char *k, const char *w) {
    from_hex(k, scalar);
    from_hex(w, want);
    x25519_base(got, scalar);
    result(name, same_bytes(got, want, 32));
}

// k = u = 9, then n times k, u = x25519(k, u), k
void iteration_case(const char *name, int n, const char *w) {
    int i = 0;
    for (i = 0; i < 32; i++) {
        scalar[i] = 0;
        point[i] = 0;
    }
    scalar[0] = 9;
    point[0] = 9;
    for (int r = 0; r < n; r++) {
        x25519(got, scalar, point);
        for (i = 0; i < 32; i++) {
            point[i] = scalar[i];
            scalar[i] = got[i];
        }
    }
    from_hex(w, want);
    result(name, same_bytes(scalar, want, 32));
}

void test_x25519() {
    x_case("rfc 7748 5.2 1", "a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4",
           "e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c",
           "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552");
    x_case("rfc 7748 5.2 2", "4b66e9d4d1b4673c5ad22691957d6af5c11b6421e0ea01d42ca4169e7918ba0d",
           "e5210f12786811d3f4b7959d0538ae2c31dbe7106fc03c3efc4cd549c715a493",
           "95cbde9476e8907d7aade45cb4b873f88b595a68799fa152e6f8f7647aac7957");
    x_case("u = 0", "d43c163b10feb5e94fe75e34657f2bdb5c6173ba6ea75682247e987ea5fd3faf",
           "0000000000000000000000000000000000000000000000000000000000000000",
           "0000000000000000000000000000000000000000000000000000000000000000");
    x_case("u = 1", "d43c163b10feb5e94fe75e34657f2bdb5c6173ba6ea75682247e987ea5fd3faf",
           "0100000000000000000000000000000000000000000000000000000000000000",
           "0000000000000000000000000000000000000000000000000000000000000000");
    x_case("u = p - 1", "d43c163b10feb5e94fe75e34657f2bdb5c6173ba6ea75682247e987ea5fd3faf",
           "ecffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff7f",
           "0000000000000000000000000000000000000000000000000000000000000000");
    x_case("u = p", "d43c163b10feb5e94fe75e34657f2bdb5c6173ba6ea75682247e987ea5fd3faf",
           "edffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff7f",
           "0000000000000000000000000000000000000000000000000000000000000000");
    x_case("u = p + 1", "d43c163b10feb5e94fe75e34657f2bdb5c6173ba6ea75682247e987ea5fd3faf",
           "eeffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff7f",
           "0000000000000000000000000000000000000000000000000000000000000000");
    x_case("u = 2^255 - 1", "d43c163b10feb5e94fe75e34657f2bdb5c6173ba6ea75682247e987ea5fd3faf",
           "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff7f",
           "39b80a2a12c49e6e0df608891152ea6e47a1e138f5a1281774945273d5d15771");
    x_case("u with the top bit", "d43c163b10feb5e94fe75e34657f2bdb5c6173ba6ea75682247e987ea5fd3faf",
           "e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1ccc",
           "fd23b7cc7bbb8fb04a2bf7e2a0ea625e57bdeed814e383430ebb4d802985971a");
    x_case("random 1", "ccedf8619907979f0630996bb3ec0ee57883e3178e3eeb08ce495861be50bd79",
           "f32c8e9e1c3001acf5c165131cec7d0fbeb66beb512fd74fecfa84d49c0fb80e",
           "e892ea8ac2d6e5321a998ca17bac36583c24cb2d84e4b6f7665a59d676f6534d");
    x_case("random 2", "633221ce9cfe6f1e507df12bcd3d661a977fb981a817aca47403d542920442fe",
           "3b26648df07be28c4719e9c8703eaae022db75d244a163830156ed014d8daaa8",
           "efda10c82fe9de753e8decc2a2ecd01775fef6f5dccf6026f1a4908c0e471404");
    x_case("random 3", "534dada6ce92a0cc32b6b754ae118b926c90331cc11e082921bcf18b5360bd49",
           "bb3ef69d727229c4d0309669e562f604ad5ebbdcfbcc4b087323183d1378556e",
           "84863bdf005f194b58514256266f45c285b7a9a35375f3ceb0a68d3016190f3c");
    x_case("random 4", "44dac7e10b1cea28ab079fb2fe7f71052a37035294b72c6164263c6beaf6f1d5",
           "c60c8dc92fd89bb7e22e81f5e3f32baa593a26c24df87ba98493cf4ecfddfbd2",
           "e9071fa6056eacdc36b6f66693d902817a544320faf6da5f1707e0868abd7c0a");
}

void test_dh() {
    base_case("rfc 7748 6.1 alice", "77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a",
              "8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a");
    base_case("rfc 7748 6.1 bob", "5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb",
              "de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f");
    x_case("rfc 7748 6.1 alice shared", "77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a",
           "de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f",
           "4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742");
    x_case("rfc 7748 6.1 bob shared", "5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb",
           "8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a",
           "4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742");
    base_case("base random 1", "69731ad11aafe310bf06bac82ef7a0d837c45b7250cde16fa1e921e0e606f71d",
              "f8b9b0d230f2af9fc756ede009d2748d996a6d944ec41f8be2da60fec48ef806");
    base_case("base random 2", "2f4a855c88af52693aae49654c2b922f752b54352379c963da61a3790b4fff9d",
              "88a4b3dd2d1653640ba56df771b036eb1ab139fdc3d8e5f1e1955c9feaff2f78");
}

void test_iteration() {
    iteration_case("rfc 7748 5.2 one iteration", 1, "422c8e7a6227d7bca1350b3e2bb7279f7897b87bb6854b783c60e80311ae3079");
}

int main() {
    test_x25519();
    test_dh();
    test_iteration();
    print("x25519: ");
    print_int(passed);
    print(" of ");
    print_int(checked);
    println(" ok");
    return 0;
}
