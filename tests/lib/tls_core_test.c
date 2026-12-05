// The tests of lib\tls_core.c: the handshake of RFC 8448 3 (the secrets, the ivs and both Finished; the server's
// messages in pieces that cut them anywhere; a wrong Finished), ServerHellos (that of the trace with AES, changed to
// ChaCha20, a HelloRetryRequest, one without TLS 1.3, broken ones), records sealed and opened (padding, a changed
// record) and the ClientHello. The expected values come from a key schedule in Python, checked against the values of
// RFC 8448, and from the Python package cryptography. check.cmd runs it on Windows; on a board: upload it and type
// "run tls_core_test" in the console.
// output: tls core: 54 of 54 ok
#include "console.c"
#include "tls_core.c"

char msg[1000];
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

void check(const char *name, char *p, int n, const char *w) {
    from_hex(w, msg + 500);
    int ok = 1;
    for (int i = 0; i < n; i++) {
        if (p[i] != msg[500 + i])
            ok = 0;
    }
    result(name, ok);
}

void check_int(const char *name, int v, int want) {
    if (v != want) {
        print("  (");
        print_int(v);
        print(" instead of ");
        print_int(want);
        println(")");
    }
    result(name, v == want);
}

void add_hex(const char *s) {
    tls_transcript_add(msg, from_hex(s, msg));
}

int flight(const char *s) {
    return tls_handshake_in(msg, from_hex(s, msg));
}

int hello(const char *s) {
    return tls_server_hello(msg, from_hex(s, msg));
}

// the n bytes of s at msg + 5, sealed there: msg
char *seal(const char *s, int t) {
    int n = from_hex(s, msg + 5);
    tls_seal(msg, n, t);
    return msg;
}

int open_hex(const char *s) {
    return tls_open(msg, from_hex(s, msg));
}

void test_trace() {
    from_hex("49af42ba7f7994852d713ef2784bcbcaa7911de26adc5642cb634540e7ea5005", tls_priv);
    from_hex("c9828876112095fe66762bdbf7c672e156d6cc253b833df1dd69b1b04e751f0f", tls_server_pub);
    x25519(tls_shared, tls_priv, tls_server_pub);
    check("x25519 shared", tls_shared, 32, "8bd4054fb55b9d63fdfbacf9f04b9f0d35e6d63f537563efd46272900f89492d");
    sha256_start(TLS_HASH);
    add_hex("010000c00303cb34ecb1e78163ba1c38c6dacb196a6dffa21a8d9912ec18a2ef"
            "6283024dece7000006130113031302010000910000000b000900000673657276"
            "6572ff01000100000a00140012001d0017001800190100010101020103010400"
            "230000003300260024001d002099381de560e4bd43d23d8e435a7dbafeb3c06e"
            "51c13cae4d5413691e529aaf2c002b0003020304000d0020001e040305030603"
            "020308040805080604010501060102010402050206020202002d00020101001c"
            "00024001");
    add_hex("020000560303a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155"
            "772ed3e2692800130100002e00330024001d0020c9828876112095fe66762bdb"
            "f7c672e156d6cc253b833df1dd69b1b04e751f0f002b00020304");
    tls_handshake_keys();
    check("handshake secret", tls_secret, 32, "1dc826e93606aa6fdc0aadc12f741b01046aa6b99f691ed221a9f0ca043fbeac");
    check("c hs traffic", tls_c_secret, 32, "b3eddb126e067f35a780b3abf45e2d8f3b1a950738f52e9600746a0e27a55a21");
    check("s hs traffic", tls_s_secret, 32, "b67b7d690cc16c4e75e54213cb2d37b4e9c912bcded9105d42befd59d391ad38");
    check("master secret", tls_master, 32, "18df06843d13a08bf2a449844c5f8a478001bc4d4c627984d5a41da8d0402919");
    check("c hs iv", tls_c_iv, 12, "5bd3c71b836e0b76bb73265f");
    check("s hs iv", tls_s_iv, 12, "5d313eb2671276ee13000b30");
    check("c hs key (32)", tls_c_key, 32, "73bfffe9212112f34b54106f2be9617a394d95c8f360452bd4ef2be66b9d8392");
    check("s hs key (32)", tls_s_key, 32, "ac70443f7fe3bdaf568b1dcdb0a7f3fea098bca189c3455ba41fcd9d488348a4");
    check_int("flight piece 1", flight("08"), 0);
    check_int("flight piece 2", flight("000024"), 0);
    check_int("flight piece 3", flight("0022"), 0);
    check_int("flight piece 4", flight(
              "000a00140012001d00170018001901000101010201030104001c000240010000"
              "00000b0001b9000001b50001b0308201ac30820115a003020102020102300d06"
              "092a864886f70d01010b0500300e310c300a06035504031303727361301e170d"
              "31363037"), 0);
    check_int("flight piece 5", flight(
              "33303031323335395a170d3236303733303031323335395a300e310c300a0603"
              "550403130372736130819f300d06092a864886f70d010101050003818d003081"
              "8902818100b4bb498f8279303d980836399b36c6988c0c68de55e1bdb826d390"
              "1a2461eafd2de49a91d015abbc9a95137ace6c1af19eaa6af98c7ced43120998"
              "e187a80ee0ccb0524b1b018c3e0b63264d449a6d38e22a5fda43084674803053"
              "0ef0461c8ca9d9efbfae8ea6d1d03e2bd193eff0ab9a8002c47428a6d35a8d88"
              "d79f7f1e3f0203010001a31a301830090603551d1304023000300b0603551d0f"
              "0404030205a0300d06092a864886f70d01010b05000381810085aad2a0e5b927"
              "6b908c65f73a7267170618a54c5f8a7b337d2df7a594365417f2eae8f8a58c8f"
              "8172f9319cf36b7fd6c55b80"), 0);
    check_int("flight piece 6", flight(
              "f21a03015156726096fd335e5e67f2dbf102702e608ccae6bec1fc63a42a99be"
              "5c3eb7107c3c54e9b9eb2bd5203b1c3b84e0a8b2f759409ba3eac9d91d402dcc"
              "0cc8f8961229ac9187b42b4de100000f000084080400805a747c5d88fa9bd2e5"
              "5ab085a61015b7211f824cd484145ab3ff52f1fda8477b0b7abc90db78e2d33a"
              "5c141a078653fa6bef780c5ea248eeaaa785c4f394cab6d30bbe8d4859ee511f"
              "602957b15411ac027671459e46445c9ea58c181e818e95b8c3fb0bf3278409d3"
              "be152a3da5043e063dda65cdf5aea20d53dfacd42f74f3140000209b9b141d90"
              "6337fbd2cbdce71df4deda4ab42c309572cb7fffee5454b78f0718"), 1);
    tls_finished(tls_c_secret, got);
    check("client finished", got, 32, "a8ec436d677634ae525ac1fcebe11a039ec17694fac6e98527b642f2edd5ce61");
    tls_app_keys();
    check("c ap traffic", tls_c_secret, 32, "9e40646ce79a7f9dc05af8889bce6552875afa0b06df0087f792ebb7c17504a5");
    check("s ap traffic", tls_s_secret, 32, "a11af9f05531f856ad47116b45a950328204b4f44bfb6b3a4b4f1f3fcb631643");
    check("s ap iv", tls_s_iv, 12, "cf782b88dd83549aadf1e984");
    check("c ap key (32)", tls_c_key, 32, "c8afd24f48952725381a54085e8d8e3856d8d89e3019243b30a9db54809a3732");
    check("c ap iv", tls_c_iv, 12, "5b78923dee08579033e523d9");
    sha256_start(TLS_HASH);
    add_hex("010000c00303cb34ecb1e78163ba1c38c6dacb196a6dffa21a8d9912ec18a2ef"
            "6283024dece7000006130113031302010000910000000b000900000673657276"
            "6572ff01000100000a00140012001d0017001800190100010101020103010400"
            "230000003300260024001d002099381de560e4bd43d23d8e435a7dbafeb3c06e"
            "51c13cae4d5413691e529aaf2c002b0003020304000d0020001e040305030603"
            "020308040805080604010501060102010402050206020202002d00020101001c"
            "00024001");
    add_hex("020000560303a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155"
            "772ed3e2692800130100002e00330024001d0020c9828876112095fe66762bdb"
            "f7c672e156d6cc253b833df1dd69b1b04e751f0f002b00020304");
    tls_handshake_keys();
    check_int("a wrong server finished", flight(
              "080000240022000a00140012001d00170018001901000101010201030104001c"
              "00024001000000000b0001b9000001b50001b0308201ac30820115a003020102"
              "020102300d06092a864886f70d01010b0500300e310c300a0603550403130372"
              "7361301e170d3136303733303031323335395a170d3236303733303031323335"
              "395a300e310c300a0603550403130372736130819f300d06092a864886f70d01"
              "0101050003818d0030818902818100b4bb498f8279303d980836399b36c6988c"
              "0c68de55e1bdb826d3901a2461eafd2de49a91d015abbc9a95137ace6c1af19e"
              "aa6af98c7ced43120998e187a80ee0ccb0524b1b018c3e0b63264d449a6d38e2"
              "2a5fda430846748030530ef0461c8ca9d9efbfae8ea6d1d03e2bd193eff0ab9a"
              "8002c47428a6d35a8d88d79f7f1e3f0203010001a31a301830090603551d1304"
              "023000300b0603551d0f0404030205a0300d06092a864886f70d01010b050003"
              "81810085aad2a0e5b9276b908c65f73a7267170618a54c5f8a7b337d2df7a594"
              "365417f2eae8f8a58c8f8172f9319cf36b7fd6c55b80f21a03015156726096fd"
              "335e5e67f2dbf102702e608ccae6bec1fc63a42a99be5c3eb7107c3c54e9b9eb"
              "2bd5203b1c3b84e0a8b2f759409ba3eac9d91d402dcc0cc8f8961229ac9187b4"
              "2b4de100000f000084080400805a747c5d88fa9bd2e55ab085a61015b7211f82"
              "4cd484145ab3ff52f1fda8477b0b7abc90db78e2d33a5c141a078653fa6bef78"
              "0c5ea248eeaaa785c4f394cab6d30bbe8d4859ee511f602957b15411ac027671"
              "459e46445c9ea58c181e818e95b8c3fb0bf3278409d3be152a3da5043e063dda"
              "65cdf5aea20d53dfacd42f74f3140000209b9b141d906336fbd2cbdce71df4de"
              "da4ab42c309572cb7fffee5454b78f0718"), TLS_FINISHED);
}

void test_server_hello() {
    check_int("rfc 8448 hello: aes, not chacha", hello(
              "020000560303a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155"
              "772ed3e2692800130100002e00330024001d0020c9828876112095fe66762bdb"
              "f7c672e156d6cc253b833df1dd69b1b04e751f0f002b00020304"), TLS_SUITE);
    for (int i = 0; i < 32; i++)
        tls_server_pub[i] = 0;
    check_int("chacha hello", hello(
              "020000560303a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155"
              "772ed3e2692800130300002e00330024001d0020c9828876112095fe66762bdb"
              "f7c672e156d6cc253b833df1dd69b1b04e751f0f002b00020304"), TLS_OK);
    check("its key", tls_server_pub, 32, "c9828876112095fe66762bdbf7c672e156d6cc253b833df1dd69b1b04e751f0f");
    check_int("hello retry request", hello(
              "020000560303cf21ad74e59a6111be1d8c021e65b891c2a211167abb8c5e079e"
              "09e2c8a8339c00130300002e00330024001d0020c9828876112095fe66762bdb"
              "f7c672e156d6cc253b833df1dd69b1b04e751f0f002b00020304"), TLS_RETRY);
    check_int("no tls 1.3", hello(
              "020000500303a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155"
              "772ed3e2692800130300002800330024001d0020c9828876112095fe66762bdb"
              "f7c672e156d6cc253b833df1dd69b1b04e751f0f"), TLS_NO_13);
    check_int("cut short", hello(
              "020000560303a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155"
              "772ed3e2692800130300002e00330024001d0020c9828876112095fe"), TLS_BAD_HELLO);
    check_int("not a server hello", hello(
              "010000c00303cb34ecb1e78163ba1c38c6dacb196a6dffa21a8d9912ec18a2ef"
              "6283024dece7000006130113031302010000910000000b000900000673657276"
              "6572ff01000100000a00140012001d0017001800190100010101020103010400"
              "230000003300260024001d002099381de560e4bd43d23d8e435a7dbafeb3c06e"
              "51c13cae4d5413691e529aaf2c002b0003020304000d0020001e040305030603"
              "020308040805080604010501060102010402050206020202002d00020101001c"
              "00024001"), TLS_BAD_HELLO);
}

void test_records() {
    from_hex("1419cdbc091cea65d91b5b0bf48b10fcd2823337e218cf38c3de7723a0e1f992", tls_c_key);
    from_hex("39f42b6778de97dc3daa77ad", tls_c_iv);
    from_hex("9bc143611440e13a4989aab9bd89911ff3cffc4681ddb85f3ab552f143a351b8", tls_s_key);
    from_hex("819508036fd96a2e3fff8d7a", tls_s_iv);
    tls_c_seq = 0;
    tls_s_seq = 0;
    check("seal 36 bytes, type 22", seal(
          "840815f66393ddc0a1a736a252b5a02742658f5c664cd568458a49c5195b747e"
          "211556df", 22), 58,
          "1703030035cd46cc9fc0e69d635c733151843d93a84c99b9c83ee2d93407098e"
          "92398749b12c0a2721ebf451df136f77f9f66f6fe06bb855cd85");
    check("seal 0 bytes, type 23", seal("", 23), 22, "1703030011d0b1144b03704a995cb08e5d4a8fe967af");
    check("seal 1 bytes, type 23", seal("dd", 23), 23, "170303001223ef4c0d9e985fd8ffc342ad33019160b1fd");
    check("seal 300 bytes, type 23", seal(
          "f80da100376a60d7e684095929edcc2990ac6fbd81ee6cdfdbd6baffb03c7f7d"
          "85eb5a342f34b706db498e8b3091b73b4a9873ef94124c7550d8a8fca7e76268"
          "d23f6043ea314f833e1e6dbb7b3b50fc9a39dcc6687a98ec1d261a43db3064c0"
          "6bb017593236878d393448bd6f2672f2dee7f0e25d7cfc5d6f9c9e7b52409f71"
          "9f64e861b8c755a1a641972d50f678cb019ec0619c6da5cff530ba2becef6291"
          "a9b2a66f885e08d3bc020a3815464b7a947fa873281469abacadc27d3f51e805"
          "302bdf6e3a2d775ac515c53658fe4a01e1d81ddbb305dee640b51289389a649a"
          "0858866b78356623ade5675fa561cdb022f18d844719c8cfff4165d01eb3a5b4"
          "c6b4d5ed4117618fd81daf190a82f045891511c78dbf8ecacf47b035a5930504"
          "29f551264074ad9c76b0c0ce", 23), 322,
          "170303013d3cb8dce9468d2e5d3521ec2163815f4d1a58bda37fd787d27bce76"
          "043986d8f88750e5b81f8ccf24696f11a3f4399d8def14ff073758e93e2927ea"
          "31255a85f9ddf819736f6f46ad9a2ef7343951c7376d6b76ab06cf89f0cffe1d"
          "35b65fbaf6742337702ab0fb4e28d6e343afba2ab5333b72b94337f9004282a7"
          "1e07c6a87b860f26b838081646ff6b776e0479e918cb06b43106fe481df5f1ee"
          "7398b85046d3573cb14afd6c173f8c45d8a8a7fe52f5729fbf65c208c7b0bcf3"
          "7c1c12b1889e91054439efd5ee671a4376b09555a738253c2d9ca5df5002c437"
          "ea5892bd26798b1613bf0316092519237cbf6091bd04399227c3625b821dd021"
          "9ceb751d56745a2e0b72bed4fa3288255f8ad91225de30917f6752c0aff19d57"
          "73ab701c635b1173aacf6f1b8359a1cdea993f6a3e8b11d6ddfc3212d5180ba2"
          "082b");
    check("seal 2 bytes, type 21", seal("4b46", 21), 24, "170303001369411c2f315ccc6dd7cce61e9a05d5a8e2aa7e");
    check_int("open 100 bytes, type 22, padding 0: length", open_hex(
              "17030300750ba0a8e8703a5228903d08bad91d535c5d5aac88c6314484754536"
              "8c25fc9e1b53d42f630a4a3b0a231d1c9f096d693733774e024b2db9b2c40263"
              "9166da533b4710bc0f9ddf10fd35209fef8e849b6e4333228e401e43d1557005"
              "a7e93f833164036439b7b5b811ec9c57169bd13a8321c9c4c515"), 100);
    check_int("  its type", tls_type, 22);
    check("  its bytes", msg + 5, 100,
          "92034777f9eed4c38b6e581857f3f0f2a8e5aa917486d282f9cd1eb0beef60c4"
          "5ea07c06e2c3f698094a2ef236b5c4e88fe99edf5b367bbda325eb60f16af374"
          "5a470c6918afbf5f816b2c54535d5fd63f178f50a7d1ac3abe0dc79d0db373bc"
          "a6f13b78");
    check_int("open 50 bytes, type 23, padding 7: length", open_hex(
              "170303004a00579a0ae6ebd664fc1953225cb6c8b346a58967bfe6819fab50fd"
              "680d2a75a76841d7628a0949d3e8199ccd92d3a557d6fc50a26f36fd7b68a935"
              "688627bdc5c8bdcc42571fd3b2f5ee"), 50);
    check_int("  its type", tls_type, 23);
    check("  its bytes", msg + 5, 50,
          "6aa0587dce50d965e5b59b2aa2a50085acd02049ed00d3192aadc58bd99b94ee"
          "86689d17ad2c3a5efc70e37295727b3e954c");
    check_int("open 0 bytes, type 23, padding 0: length", open_hex("17030300119723a03a967152e4ac5195308544bfb3ad"), 0);
    check_int("  its type", tls_type, 23);
    check("  its bytes", msg + 5, 0, "");
    check_int("open 2 bytes, type 21, padding 3: length", open_hex(
              "17030300165336970a8a51d3cb4bd9d40527a3c062134a082f779f"), 2);
    check_int("  its type", tls_type, 21);
    check("  its bytes", msg + 5, 2, "3a55");
    check_int("a changed record refused", open_hex("17030300166eaa22a481bd55a4abf31dedefce0cb742ba3a002cb9"), -1);
    check_int("the next one still opens", open_hex("17030300166eaa62a481bd55a4abf31dedefce0cb742ba3a002cb9"), 5);
}

void test_client_hello() {
    from_hex("58ed254f9d82d6b6f9bb5c417b9a552e1c1858380e9f98fba3c0df0fc313cdfd", tls_priv);
    from_hex("6bc15ac59cc45f711bb1c52723409d2bb987a09e9d5e122d5f39ac5f0d5a2299", tls_random);
    from_hex("524e2248a7f114a1412c53cbb32c1f05d0a1f4999a8523b897b82db4e6503c75", tls_session);
    check_int("client hello 'example.com': length", tls_client_hello("example.com"), 189);
    check("  its bytes", tls_ch, 189,
          "16030100b8010000b403036bc15ac59cc45f711bb1c52723409d2bb987a09e9d"
          "5e122d5f39ac5f0d5a229920524e2248a7f114a1412c53cbb32c1f05d0a1f499"
          "9a8523b897b82db4e6503c75000213030100006900000010000e00000b657861"
          "6d706c652e636f6d000a00040002001d000d0012001004030503080408050806"
          "040105010601002b0003020304002d00020101003300260024001d002060ab9d"
          "c122d076fe763bd9e28356808e8065c70c900d05422992eca6f88de51a");
    tls_transcript_hash(got);
    check("  the transcript", got, 32, "dc0cabc029128e122901d800349765e77a3c3ff156663c5af4488f4231a6a1e7");
    from_hex("3f78594e7485f3fc2ea74f5a63ad52a436f5ae14b0ed15b6e1f29424f4793f58", tls_priv);
    from_hex("7a04293d0ad08cdd75b43835e46060bbcd816937efc0d309b6fc2253d697367c", tls_random);
    from_hex("d45ccd9bd5d4fe809da199afb722d2e25f71fafbd288b2a9e7717bcd39c0dc76", tls_session);
    check_int("client hello '': length", tls_client_hello(""), 169);
    check("  its bytes", tls_ch, 169,
          "16030100a4010000a003037a04293d0ad08cdd75b43835e46060bbcd816937ef"
          "c0d309b6fc2253d697367c20d45ccd9bd5d4fe809da199afb722d2e25f71fafb"
          "d288b2a9e7717bcd39c0dc760002130301000055000a00040002001d000d0012"
          "001004030503080408050806040105010601002b0003020304002d0002010100"
          "3300260024001d0020dd65ade46a28d1a42df8412fb3db8de51c8b44d85758de"
          "0db534eb1424219605");
    tls_transcript_hash(got);
    check("  the transcript", got, 32, "5193cecf9edda4d9ad3cf40bb22b4833d60f50555d2929dcb3269167ad9bad93");
}

int main() {
    test_trace();
    test_server_hello();
    test_records();
    test_client_hello();
    print("tls core: ");
    print_int(passed);
    print(" of ");
    print_int(checked);
    println(" ok");
    return 0;
}
