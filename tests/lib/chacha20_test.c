// The tests of lib\chacha20.c: ChaCha20 (the block of RFC 8439 2.3.2, the encryption of 2.4.2, random ones),
// Poly1305 (2.5.2, the edge cases of A.3 where h comes near p, random ones) and ChaCha20-Poly1305 (2.8.2 and random
// lengths of aad and text: sealed, opened again, and refused with a changed tag). The expected values are those of
// the Python package cryptography, checked against the values printed in RFC 8439. check.cmd runs it on Windows; on a
// board: upload it and type "run chacha20_test" in the console.
// output: chacha20 poly1305 aead: 56 of 56 ok
#include "console.c"
#include "chacha20.c"

char key[32];
char nonce[12];
char aad[64];
char text[400];
char want[400];
char want_tag[16];
char got[400];
char tag[16];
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
void result(const char *name, const char *what, int ok) {
    checked++;
    if (ok) {
        passed++;
        return;
    }
    print("FAIL ");
    print(name);
    print(": ");
    println(what);
}

void block_case(const char *name, const char *k, unsigned counter, const char *nn, const char *w) {
    from_hex(k, key);
    from_hex(nn, nonce);
    from_hex(w, want);
    chacha20_block(key, counter, nonce, got);
    result(name, "the block", same_bytes(got, want, 64));
}

void xor_case(const char *name, const char *k, unsigned counter, const char *nn, const char *t, const char *w) {
    from_hex(k, key);
    from_hex(nn, nonce);
    int n = from_hex(t, got);
    from_hex(w, want);
    chacha20_xor(key, counter, nonce, got, n);
    result(name, "the cipher text", same_bytes(got, want, n));
}

void poly_case(const char *name, const char *k, const char *m, const char *w) {
    from_hex(k, key);
    int n = from_hex(m, text);
    from_hex(w, want_tag);
    poly1305(key, text, n, tag);
    result(name, "the tag", same_bytes(tag, want_tag, 16));
}

void aead_case(const char *name, const char *k, const char *nn, const char *a, const char *t, const char *w,
               const char *wt) {
    from_hex(k, key);
    from_hex(nn, nonce);
    int an = from_hex(a, aad);
    int n = from_hex(t, text);
    from_hex(w, want);
    from_hex(wt, want_tag);
    for (int i = 0; i < n; i++)
        got[i] = text[i];
    aead_seal(key, nonce, aad, an, got, n, tag);
    result(name, "sealed", same_bytes(got, want, n) && same_bytes(tag, want_tag, 16));
    int ok = aead_open(key, nonce, aad, an, got, n, tag);
    result(name, "opened", ok && same_bytes(got, text, n));
    // the same cipher text with one bit of the tag changed: refused, the text left as it was
    aead_seal(key, nonce, aad, an, got, n, tag);
    tag[5] = tag[5] ^ 0x10;
    ok = aead_open(key, nonce, aad, an, got, n, tag);
    result(name, "a changed tag refused", !ok && same_bytes(got, want, n));
}

void test_block() {
    block_case("rfc 8439 2.3.2", "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", 0x00000001,
               "000000090000004a00000000",
               "10f1e7e4d13b5915500fdd1fa32071c4c7d1f4c733c068030422aa9ac3d46c4e"
               "d2826446079faa0914c2d705d98b02a2b5129cd1de164eb9cbd083e8a2503c4e");
    block_case("block random 1", "0511ba4c8957cb875c3584f66690bcb4426db7c5266bb2ffb33fe94ceda1eeb2", 0xB33735C1,
               "9e394bb33f6012b23995b148",
               "2386e35ba8b237c10e5d4682b54676fd3c54f8b403902eb7228bbc75386b97f9"
               "ba392b9122a144964498f4683c5ae2035606346afb1db1055f10c6b852ef0d73");
    block_case("block random 2", "f847ef7e11a2b70bf36907bcf20eb8023b8ed2277f677e3a3979e2dc4d1f5e7b", 0x0DB7D2CD,
               "6f5568e77f5c132f192604a7",
               "9ec11cfd5c190bfdffa0b87e88aa4c8980a14151ba5b59c58b07a9a369021dab"
               "e89617a3b40c633a094165acae30b324981afaf0e4619814b8ea4d78e66ec2b5");
}

void test_xor() {
    xor_case("rfc 8439 2.4.2", "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", 0x00000001,
             "000000000000004a00000000",
             "4c616469657320616e642047656e746c656d656e206f662074686520636c6173"
             "73206f66202739393a204966204920636f756c64206f6666657220796f75206f"
             "6e6c79206f6e652074697020666f7220746865206675747572652c2073756e73"
             "637265656e20776f756c642062652069742e",
             "6e2e359a2568f98041ba0728dd0d6981e97e7aec1d4360c20a27afccfd9fae0b"
             "f91b65c5524733ab8f593dabcd62b3571639d624e65152ab8f530c359f0861d8"
             "07ca0dbf500d6a6156a38e088a22b65e52bc514d16ccf806818ce91ab7793736"
             "5af90bbf74a35be6b40b8eedf2785e42874d");
    xor_case("xor 1 bytes", "926eebea4ccf3a3e6b2dad65e450947e96bf05ee1e5d39c03c827e94e76fdc2c", 0x7BB32F2D,
             "62c450577bd90e6f5a5c5e03", "81", "ea");
    xor_case("xor 63 bytes", "1c446a77ac9c0562d77fb286148e735cf052713852e9b11b4d6e43bb53fe9bea", 0x3EB35489,
             "694f1c5bf0c62efddf15974d",
             "132309e06d82f1d11a6420ac54e60a253d1a369b1c93811e70c8503b3d32928f"
             "91825610679786b9a98bf8dd7b2e0c1d6adc1ef30cd40204b0007cc13275e9",
             "fbd6d3c0b37848818462b545155b29adbede57c4ed2343215dada025f69df4e6"
             "d65702f5c6638178e349ce21b05d0497b447c759ff00f2875f4d7a598ee484");
    xor_case("xor 64 bytes", "c239e880f7f13f4e6cc0ec42e41af71e242527d481f08be86b209576ef849b3d", 0x39D8B0D4,
             "eedec436e93a2bdb3e39f9d3",
             "2b345dda6e15fa902462a4b59679c9c648dc6c64cd6b5508b48cc1f3bc48ad64"
             "391f34458075aa7a53afbe363eb36784f73f61f8e036ce1581690354a2855982",
             "f7234714d479690cd779e1c5f92f984eca6faf5bd941013ae8034bb24b05be1a"
             "d9def83a2522ba69e250c7071037e625401f81fdd18612db3073fad7a9a713ad");
    xor_case("xor 65 bytes", "ebe27f70a146833b7f4e38b0ce481c69d515d0ab4c9707f2bc68a778b4333f75", 0x343B41A2,
             "ef544e20d39fcabbb22a24d5",
             "320eca0c16c332e45c37171b6de032c58deff12f4a2c1222282a2e4e5b013a18"
             "285c8283ccad896c0ca1503abb9f07c8caeb5f605de0b4b82f1bf5cd62936976"
             "eb",
             "348a1a163800731139e0fa99dcb499eb8ade2e680cec854bc120ba3e97c4a7df"
             "23b7cbb991c7eef17e72fae76240bde5f1b7041bbaf29d4fcd6c613b46b65098"
             "32");
    xor_case("xor 200 bytes", "0980997c769060fe1e91d30696d2902b10f629336cba6a4d0d45b3cf609b70b6", 0x2EF946DD,
             "4ffa0198fdf67fbaf8fb9988",
             "47c1101d20b86c8266914efccf30126602bb552546b262e02a98ea95bb1e80ff"
             "16a48f26f0fc5fc84e481daad489dbb0e55af2f9c3d2451d8ce56886fe2f8e3c"
             "31ca8c37b1a9b889ca1bdceb95fb897d16705f6113485329d36263dede3b306b"
             "a1a4c7b9d912dde51644d66db2f73522621802cd986cecfb84178035e0f42833"
             "5a89dceb4e7b6e46518c4c8af3ee3a42cfa4de13d300fdb3ed43f505367f8e84"
             "732e21d3d9eca8e073bd2d2fd374ab42c3f16b2a79795ad4173ec51182622cf0"
             "e221f4df083e0e07",
             "e8433785e7b70dcb519f6e52b7210bab1c6b84422f0bfe6423bc78326a1297e7"
             "e5941e004251b868fe708d61d0e8b5db9d376376580b900221a20132addc911e"
             "613019c08fd181a71f0da5b66d654f5001f60277f95cd8fc60e4392011152d6d"
             "8e1ebda947b678fb014e9667dc07bd95095ca0b526bb90edc53a51b8d74eebae"
             "486195b289c54deb0e816ab64378104b11325c669d63542f5bb8d936e282e58b"
             "0c9cd6b12dff37fc29bd7c0069605cfcf0c60c0f6038c2dba334c1e66d7b252c"
             "ec6c3ee4f15135c1");
}

void test_poly() {
    poly_case("rfc 8439 2.5.2", "85d6be7857556d337f4452fe42d506a80103808afb0db2fd4abff6af4149f51b",
              "43727970746f6772617068696320466f72756d2052657365617263682047726f"
              "7570", "a8061dc1305136c6c22b8baf0c0127a9");
    poly_case("a.3 zero key", "0000000000000000000000000000000000000000000000000000000000000000",
              "0000000000000000000000000000000000000000000000000000000000000000"
              "0000000000000000000000000000000000000000000000000000000000000000", "00000000000000000000000000000000");
    poly_case("a.3 r=2 h=p", "0200000000000000000000000000000000000000000000000000000000000000",
              "ffffffffffffffffffffffffffffffff", "03000000000000000000000000000000");
    poly_case("a.3 r=2 s=ff", "02000000000000000000000000000000ffffffffffffffffffffffffffffffff",
              "02000000000000000000000000000000", "03000000000000000000000000000000");
    poly_case("a.3 r=1 near p", "0100000000000000000000000000000000000000000000000000000000000000",
              "fffffffffffffffffffffffffffffffff0ffffffffffffffffffffffffffffff"
              "11000000000000000000000000000000", "05000000000000000000000000000000");
    poly_case("a.3 r=1 to zero", "0100000000000000000000000000000000000000000000000000000000000000",
              "fffffffffffffffffffffffffffffffffbfefefefefefefefefefefefefefefe"
              "01010101010101010101010101010101", "00000000000000000000000000000000");
    poly_case("a.3 r=2 fd", "0200000000000000000000000000000000000000000000000000000000000000",
              "fdffffffffffffffffffffffffffffff", "faffffffffffffffffffffffffffffff");
    poly_case("a.3 r=1 long", "0100000000000000040000000000000000000000000000000000000000000000",
              "e33594d7505e43b900000000000000003394d7505e4379cd0100000000000000"
              "0000000000000000000000000000000001000000000000000000000000000000", "14000000000000005500000000000000");
    poly_case("a.3 r=1 short", "0100000000000000040000000000000000000000000000000000000000000000",
              "e33594d7505e43b900000000000000003394d7505e4379cd0100000000000000"
              "00000000000000000000000000000000", "13000000000000000000000000000000");
    poly_case("r and s all ff", "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
              "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"
              "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff", "900fe32bc15fa8d7bca8efe4c7e37eb1");
    poly_case("poly 0 bytes", "ec3273672edd4f293801acd95441e0a187a61303ca4c5755ed88c5ae0e145fb2", "",
              "87a61303ca4c5755ed88c5ae0e145fb2");
    poly_case("poly 1 bytes", "95c4dd6a58c7f0e367e46af4510ec7a64c60226e123a219da57e12363fa38dfa", "86",
              "54dbfbfb32eaf09d036feaf02571cd4d");
    poly_case("poly 15 bytes", "2b63915da09f5088453d54cf61d6f19a69a51dc937e7372b63bc1722534d5571",
              "2491f1bd2ce2815a225c722df1388e", "fed164a1743a554191dded1ba3f78288");
    poly_case("poly 16 bytes", "a9967963c02d27ffd757d1a75a0710c98003be1af03b294c9f17fc1b732e6edb",
              "934efdb2e94890a7828837f536856cc5", "163503c1b1c56a5a5b370454649ac5d5");
    poly_case("poly 17 bytes", "b3cb8170ebc33f95040a1ea81e01960454e76d58c52abed481fde75bab1decbe",
              "cabbc9d608bc10ac28781d5dae676a2979", "78dfc6286608b581c0b9e0059386b986");
    poly_case("poly 33 bytes", "ca736b9c42f7faf866de9ca7384ff64c9a0e5a625913bfa056d4ec68d6b2f419",
              "918694930a40fc418f71d0a2d3593a6dd61ecb9f14e2383ad0dd17755ce0262e"
              "f7", "21729c539aa14bb071572059421a73c8");
    poly_case("poly 100 bytes", "fffa20f1cd473df921e7e4e8e34129043c2be2b203ca69ba3356a2d0eb7997d7",
              "35e9b2066cdf630c39db67164e28d594c22fd5da48a0250cf3bd95c6f4c9fb0f"
              "f1e43727cce9a88d84a297f6dadf61e2937d9a4ec586796d8dc9b28c86ed40e9"
              "98695207f815309e04c8b5967a257c9f5423ac7f8aa838f98dcb58eff52b3de6"
              "f253c6ff", "55da418433061229b3e3d9c2210ee5fe");
}

void test_aead() {
    aead_case("rfc 8439 2.8.2", "808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9f",
              "070000004041424344454647", "50515253c0c1c2c3c4c5c6c7",
              "4c616469657320616e642047656e746c656d656e206f662074686520636c6173"
              "73206f66202739393a204966204920636f756c64206f6666657220796f75206f"
              "6e6c79206f6e652074697020666f7220746865206675747572652c2073756e73"
              "637265656e20776f756c642062652069742e",
              "d31a8d34648e60db7b86afbc53ef7ec2a4aded51296e08fea9e2b5a736ee62d6"
              "3dbea45e8ca9671282fafb69da92728b1a71de0a9e060b2905d6a5b67ecd3b36"
              "92ddbd7f2d778b8c9803aee328091b58fab324e4fad675945585808b4831d7bc"
              "3ff4def08e4b7a9de576d26586cec64b6116", "1ae10b594f09e26a7e902ecbd0600691");
    aead_case("aead 0+0 bytes", "1ce5519b9ed46146a7f9de8dc2a995ac680b41a251d446e90ede28f2c44801df",
              "15f05f94e23b8b3f7abc5f4a", "", "", "", "7487c40a552691652884bc353d7c3000");
    aead_case("aead 0+1 bytes", "c5f80a3047a25a3eb7f4a02318a8126627783bf8afdb9dc6fd733eb99b7e8620",
              "1fdc832270b0a4e7dff662f1", "", "73", "75", "e66d43bdddef3eb61974c3f67db52206");
    aead_case("aead 13+15 bytes", "a461ab6b503be438544de4244192e5e45c5af251114c777b29f6c82739af52e2",
              "940ad215187c27c2c80b990f", "ee3ec6172ffba9cbbdc43d5630", "52157668222bf15d57e26417ce2c2c",
              "287a55239bb92a893fb4a9318c50e1", "fe33e5f65b0fc5b4541a13ec1369690b");
    aead_case("aead 16+16 bytes", "02ed029940b41524f5484cf006932f7bd677f2e5b4283ddef68db0de4e141d16",
              "d15fcd210b27b387dcf7c059", "b3a76f2456bb7235b43f498062481014", "eac531eb26c912b4003bdf9ac79c3d33",
              "c955de35fcc2fb8390694d2259069cbc", "3b72d1d382ad4eef7f25c2b37ae45438");
    aead_case("aead 5+17 bytes", "0f983c619537320939a8ded294508ddcb0d0a4ecdbf155e40705d98cd131de7b",
              "cc61c54e5056eec6d3f6e609", "6e0156004e", "3ab86ae00ee83aac620c4dcf3a2e3fb131",
              "8af9341345eba0ce3cadef7f29c5d9130e", "d426bdffc5d5db476616fb55485601f4");
    aead_case("aead 0+63 bytes", "57e3f622410cc4c52d24e9840afebb461b88e7255990e32741ba40b646060e0e",
              "7cee0f077801af780bfe40a1", "",
              "20f34ecc8f92a47ffa887ab5320f01705b7e6ac7ead0814411881d3d78773d59"
              "54bb066fb41902a4340ed27c17b62ff617c1afbd3ad81c42a3b6a4144715ca",
              "2a94a4b8d0e571cffafd5e42a32246c836969fde63714c598cb8267fb52f46e4"
              "506b46a6f07c7902240dff9c23384fc1793ba43959c4e976f673437111e456", "df35f372f2acd5949ef13dbb3a09e8d0");
    aead_case("aead 21+64 bytes", "4e5466d43a1d3e2b2b56405f66c0130a22e5d026c02290f5c23265ee4420e251",
              "2f0c4e1e87ab57f4d40b41fe", "999eef1f9c598f6a6d031c12581b64f4df7a35f6aa",
              "08f775dbefda51ff6a77c42c43c2b1862f37a9a1a92f3d0439843687c4964fb9"
              "7ab0c38269c59a969c7c5422ea83c15e6b7b2cfaa64ad5d7a70e795f173f0e8f",
              "bd934e2d2d080e3b466431a45e5bf55f400eebd58731c1be04b85e8f7d0d2447"
              "74499b895107641524bd11a8530fce4293891391ad3c84c9f9b510bd23953559", "848ad56525c1edea50aab61bedc7b97b");
    aead_case("aead 12+65 bytes", "45c3c8000475c028a99feffba130a559511e5614c96c6df40afb995cb22cf665",
              "9640c75d10d8d8bf875ed62a", "07f58eb06bb3be0ddf342248",
              "122c65b1d58dc90672c9519f42c00eb5070aa0b91186b94f6be1eda08ef98a19"
              "b1163c06276bd9bcd3307e7cba5cc40791a5817cad4b5bcd7cfc60a33b38c42c"
              "8c",
              "3eadfedbc76ac9ccd0b849e266b601c5365715d908ad9946b8570fdfc0ba22d2"
              "3476228970f6649ddf28a99aecbdf97d3dd764570ad28e0d9bc67e9840f1d4b8"
              "15", "32a16187626dd84d4922fd537661193a");
    aead_case("aead 1+300 bytes", "902b5bbef3a4b9cbe3f19879d8cdfe1a704afc484eecebdcc31282c8eacc3568",
              "7b67727ac943442561e60ec9", "7e",
              "63e2856a77f0ae258904313088e62f183ccfd998b14b0331e6a9cb0034551ab9"
              "25aaefc61a6d53a2dbecb7d3216fa3e941a4c32ceb45643331787234b028ed01"
              "8a45dca34de21b0df69ba6a4a60488cd4557c76291098bdc8b3c9568166ee755"
              "72598336f8546af714c99c05c5b03e210f0be14e3f092e8e283cb7c4ba677443"
              "7b3fe5740902eef42cc7e10ef499bf0c900c5e689a71e5684de69893af4fa18a"
              "4e459d66a4bdd2606d021e041163828e7b3110eeefcff5f7b60a2fbb77cc675d"
              "5618216458bbbe75cb710322fd48eaeda9ce59ad173b89d860b30295d62cf04d"
              "bfc9aeb5df3eb58e896bf1b4bd12ce1e086620b7e20d4f397a418ead6e7419df"
              "10773593508d576c611d8457808d04721da52dd14dc5e22043f956707cdcebf8"
              "7a5e87c8096f4dbc4ed78f6c",
              "3d2b0944250375df72f10ccceb61c3554e97bf9dbcc33be833cd931198e7cbe3"
              "69f20d43b2a783d4f8d407818d13b246bb9f81501a1db70b3aeaf995e50d93f7"
              "2d973a67c0007f31b12ea8f37d38a6c3cf39e2289d72acfa8cbfe0b81b778c3a"
              "6d41f1f1d014c0ff7f29dfc33c02a67046a9cdea2cb131e0820adbe97b24c1c8"
              "6497c8a117fae3fd716dde5481d44047a8968f64dbd3d4e033fceaf57f705876"
              "630cb145d6ef87fdef14eb0a6575c869d2094882e80e4b0274d6bfed9358c0d2"
              "193199bd451bfcd8779f43cc70f8059552874f05978cf99875d56b40ac200e39"
              "5650ca859e431354e4a064543415d0441508c29c98de82d5874732e0a836548f"
              "87e488bc31b952fc314e9e5c5eaf65c90b5a0e89dd1ed72b9d705b2ecc2aa79a"
              "8be916e00566488871712c94", "98ef842bcec2e38d1c80fdd77f50f223");
}

int main() {
    test_block();
    test_xor();
    test_poly();
    test_aead();
    print("chacha20 poly1305 aead: ");
    print_int(passed);
    print(" of ");
    print_int(checked);
    println(" ok");
    return 0;
}
