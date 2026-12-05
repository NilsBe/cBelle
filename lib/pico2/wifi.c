// The WiFi of the Pico 2 W for C programs, for include "wifi.c" (after console.c): the functions of
// lib\esp32\wifi.c of the ESP32, so net.c and tcp.c run alike. The console does the
// work (boards/pico/console_wifi.asm): it starts the WiFi chip with its firmware (the files Prepare Board puts on a
// W) and joins the network it keeps (wlan set in the console); a program calls it through wl_call, one function of the
// console with the operation in its first argument. The chip and the network stay after a program: the next one (and
// wlan in the console) finds them.
//
// The chip keeps the frames that come until wifi_recv takes them (a few; more are lost): a program calls wifi_recv
// (net_recv of net.c) again and again while it waits for something.
//
// The names of the parameters and local variables here begin with wl_: in cBelle a local may not have the name of a
// global of the program that includes this file.

// wl_call of the console (console_version 3; 4 with the scan): the operation, then up to three arguments
#pragma at 0x20079ED0
int wl_call(int wl_op, int wl_a, int wl_b, int wl_c);
#pragma at 0x20079ED0
int wl_call_p(int wl_op, char *wl_p, int wl_n, int wl_ms);
#pragma at 0x20079ED0
char *wl_call_text(int wl_op, int wl_a, int wl_b, int wl_c);

enum {
    WIFI_E_LINK = 0x7F6,  // wifi_connect_saved: the network did not take the board (wifi_error_text says why)
    WIFI_E_TIME = 0x7F7,  // (the ESP32: no answer of the access point)
    WIFI_E_FILES = 0x7F9,  // the WiFi chip did not start (its files are not on the board? Prepare Board puts them there)
    WIFI_E_NONET = 0x7FA,  // wifi_connect_saved: the board keeps no network (wlan set in the console)
    WIFI_E_NOWIFI = 0x7FB,  // the board has no WiFi chip (a Pico 2, not a Pico 2 W)
    WIFI_E_OFF = 0x7FC,  // wifi_send: the board is in no network
    WIFI_E_LEN = 0x7FD,  // wifi_send: a frame longer than 1514 bytes
    WIFI_E_CHIP = 0x7FE,  // the firmware of the WiFi chip did not answer
    WIFI_E_CONSOLE = 0x7FF  // the console is older than this file (console_version below 3: Prepare Board updates it)
};

// a network of wifi_scan (as on the ESP32)
enum {
    WIFI_REC = 48,
    WIFI_BSSID = 0,  // 6 bytes
    WIFI_CHANNEL = 6,
    WIFI_RSSI = 7,  // signed: 0xC0 is -64 dBm
    WIFI_AUTH = 8,  // 0 open, 1 WEP, 2 WPA, 3 WPA2, 4 WPA/WPA2, 5 WPA2 Enterprise, 6 WPA3, 7 WPA2/WPA3
    WIFI_SSID = 12  // up to 32 bytes and a 0
};

// ---------- the entries for the program ----------

// the WiFi chip on (the first time: its firmware, about a second); 0 or the error
char wl_mac6[8];
int wifi_on() {
    if (console_version() < 3)
        return WIFI_E_CONSOLE;
    if ((wl_call(0, 0, 0, 0) & 2) != 0)
        return 0;
    return wl_call_p(5, wl_mac6, 0, 0);
}

// the WiFi chip off; 0
int wifi_off() {
    if (console_version() < 3)
        return WIFI_E_CONSOLE;
    return wl_call(2, 0, 0, 0);
}

// bit 0: the board is in the network; bit 1: the WiFi chip runs; bit 24: the console keeps them after the program
int wifi_status() {
    if (console_version() < 3)
        return 0;
    return wl_call(0, 0, 0, 0);
}

// an Ethernet frame (destination, source, type, data; no FCS) of wl_n bytes through the WiFi chip; 0 or the error
int wifi_send(char *wl_frame, int wl_n) {
    if (console_version() < 3)
        return WIFI_E_CONSOLE;
    return wl_call_p(3, wl_frame, wl_n, 0);
}

// the next frame the WiFi chip received (up to wl_max bytes of it into wl_buf), waiting for one up to wl_ms
// milliseconds; its length (it may be more than wl_max), 0 when none came
int wifi_recv(char *wl_buf, int wl_max, int wl_ms) {
    if (console_version() < 3)
        return 0;
    return wl_call_p(4, wl_buf, wl_max, wl_ms);
}

// the MAC of the WiFi chip into the 6 bytes at wl_buf (the chip on when it is off); 0 or the error
int wifi_mac(char *wl_buf) {
    if (console_version() < 3)
        return WIFI_E_CONSOLE;
    return wl_call_p(5, wl_buf, 0, 0);
}

// a scan of all channels (the WiFi chip on when it is off; some seconds): up to wl_max networks into wl_buf, WIFI_REC
// bytes each, each BSSID once; the number found, or minus the error (console_version 4: wl_call 11)
int wifi_scan(char *wl_buf, int wl_max) {
    if (console_version() < 4)
        return -WIFI_E_CONSOLE;
    int wl_r = wl_call_p(11, wl_buf, wl_max, 0);
    if (wl_r > wl_max)
        return -wl_r;  // (a board without the WiFi chip: WIFI_E_NOWIFI)
    return wl_r;
}

// how many pings (echo requests to the board) the console answered since its start, for example to flash the LED at
// each one; -1 when the console is older (console_version 5: wl_call 12; Prepare Board updates it) or the WiFi chip
// is off (a board without it too)
int wifi_pings() {
    if (console_version() < 5 || wl_call(0, 0, 0, 0) == 0)
        return -1;
    return wl_call(12, 0, 0, 0);
}

// at the end of a program: nothing (the console keeps the chip and the network for itself and the next program); 0
int wifi_done() {
    return 0;
}

// the milliseconds of the console (millis)
int wifi_millis() {
    return millis();
}

// waits wl_ms milliseconds (the frames that come meanwhile wait in the chip); 0
int wifi_wait(int wl_ms) {
    int wl_t0 = millis();
    while (millis() - wl_t0 < wl_ms) { }
    return 0;
}

// the IPv4 address of the board (the 4 bytes at wl_p; zeros: none) to the console (dhcp_run of net.c calls
// it); 0
int wifi_set_ip(char *wl_p) {
    if (console_version() < 3)
        return -1;
    return wl_call_p(6, wl_p, 0, 0);
}

// the IPv4 address the console knows (the last wifi_set_ip) into the 4 bytes at wl_p: 1, 0 when there is none
int wifi_get_ip(char *wl_p) {
    if (console_version() < 3)
        return 0;
    return wl_call_p(7, wl_p, 0, 0);
}

// the WiFi chip on and in the network the board keeps (wlan set in the console), as wlan on does it: 0 when the board
// is in it (at once when it is already), else the error (wifi_error_text). The first time some seconds (the firmware,
// the join)
int wifi_connect_saved() {
    if (console_version() < 3)
        return WIFI_E_CONSOLE;
    return wl_call(1, 0, 0, 0);
}

// the name of the network the board keeps (for the output of a program)
char wl_rec_in_use[128];  // the record with the higher number
char wl_name_buf[36];
int wl_best_record();
const char *wifi_saved_name() {
    if (wl_best_record() == 0)
        return "(none: wlan set in the console)";
    int wl_n = wl_rec_in_use[12];
    if (wl_n == 0 || wl_n > 32)
        return "(none: wlan set in the console)";
    for (int wl_i = 0; wl_i < wl_n; wl_i++)
        wl_name_buf[wl_i] = wl_rec_in_use[16 + wl_i];
    wl_name_buf[wl_n] = 0;
    return wl_name_buf;
}

// the name of the board (name set in the console: up to 31 characters) into wl_s: 1, else 0 (wl_s "")
int wifi_board_name(char *wl_s) {
    wl_s[0] = 0;
    if (wl_best_record() == 0 || wl_rec_in_use[80] == 0)
        return 0;
    for (int wl_i = 0; wl_i < 31; wl_i++)
        wl_s[wl_i] = wl_rec_in_use[80 + wl_i];
    wl_s[31] = 0;
    return 1;
}

// a password for telnet set (passwd set in the console)? 1, else 0
int wifi_login_set() {
    if (console_version() < 3)
        return 0;
    return wl_call(9, 0, 0, 0);
}

// the password wl_p (a 0 at its end) the one of passwd set? 1, else 0. The console makes its key as passwd does
// (PBKDF2-SHA1 with the MAC of the board as its salt): about a second, a brake for one who tries many
int wifi_login_check(char *wl_p) {
    if (console_version() < 3)
        return 0;
    return wl_call_p(10, wl_p, 0, 0);
}

// a random number: the microseconds of TIMER, then 32 bits of the ring oscillator (ROSC RANDOMBIT)
unsigned *wl_timer = (unsigned *)0x400B0000;  // TIMER0: [10] TIMERAWL, the microseconds
unsigned *wl_rosc = (unsigned *)0x400E8000;  // ROSC: [7] RANDOMBIT
unsigned wifi_random() {
    unsigned wl_r = wl_timer[10] * 1103515245;
    for (int wl_i = 0; wl_i < 32; wl_i++)
        wl_r = ((wl_r << 1) | (wl_r >> 31)) ^ (wl_rosc[7] & 1);
    return wl_r;
}

// a sentence for an error of the functions above (for the output of a program): the words of the console for its
// errors (why the chip did not start, why the network did not take the board ...)
const char *wifi_error_text(int wl_r) {
    if (wl_r < 0)
        wl_r = 0 - wl_r;
    if (wl_r == 0)
        return "no error";
    if (wl_r == WIFI_E_CONSOLE)
        return "the console of the board is older than wifi.c: Prepare Board in the Board Manager updates it";
    if (wl_r >= WIFI_E_LINK && wl_r <= WIFI_E_CHIP) {
        char *wl_t = wl_call_text(8, 0, 0, 0);
        if (wl_t != (char *)0)
            return wl_t;
    }
    if (wl_r == WIFI_E_NONET)
        return "the board keeps no WiFi network: wlan set in the console";
    return "an error of the WiFi";
}

// ---------- the network the board keeps (wlan set in the console) ----------

// The console keeps it in the two sectors behind its files (boards/pico/console_wifi.asm, wl_net_load), at the end
// of the flash: 0x3FE000 and 0x3FF000, readable at 0x10000000 + them (XIP). The valid record with the higher number
// counts. A record (128 bytes, as on the ESP32): +0 "AWN1", +4 the number, +8 bit 0: an open network, +12 the length of
// the name, +16 the name (32 bytes), +48 the key (32 bytes), +80 the name of the board (31 characters and a 0; 0:
// none), +112 the password for telnet (12 bytes of its key), +124 the CRC-32 of the bytes before it
char *wl_net_flash = (char *)0x103FE000;

// the valid record with the higher number into wl_rec_in_use: 1, or 0 when there is none
unsigned wl_record(char *wl_p);
int wl_best_record() {
    unsigned wl_best = 0;
    for (int wl_s = 0; wl_s < 2; wl_s++) {
        unsigned wl_no = wl_record(wl_net_flash + wl_s * 4096);
        if (wl_no > wl_best) {
            wl_best = wl_no;
            for (int wl_i = 0; wl_i < 128; wl_i++)
                wl_rec_in_use[wl_i] = wl_net_flash[wl_s * 4096 + wl_i];
        }
    }
    return wl_best != 0;
}

// the record at wl_p: its number when it is valid, else 0
unsigned wl_word(char *wl_p, int wl_i);
unsigned wl_crc(unsigned wl_crc0, char *wl_p, int wl_n);
unsigned wl_record(char *wl_p) {
    if (wl_word(wl_p, 0) != 0x314E5741)
        return 0;
    if (wl_crc(0, wl_p, 124) != wl_word(wl_p, 124))
        return 0;
    return wl_word(wl_p, 4);
}

// the word at wl_p + wl_i (little-endian)
unsigned wl_word(char *wl_p, int wl_i) {
    return (unsigned)wl_p[wl_i] | ((unsigned)wl_p[wl_i + 1] << 8) | ((unsigned)wl_p[wl_i + 2] << 16) | ((unsigned)wl_p[wl_i + 3] << 24);
}

// the CRC-32 (as zlib) of wl_n bytes at wl_p, going on from wl_crc0 (0 at the start)
unsigned wl_crc(unsigned wl_crc0, char *wl_p, int wl_n) {
    unsigned wl_c = wl_crc0 ^ 0xFFFFFFFF;
    for (int wl_i = 0; wl_i < wl_n; wl_i++) {
        wl_c = wl_c ^ (unsigned)wl_p[wl_i];
        for (int wl_k = 0; wl_k < 8; wl_k++) {
            if ((wl_c & 1) != 0)
                wl_c = (wl_c >> 1) ^ 0xEDB88320;
            else
                wl_c = wl_c >> 1;
        }
    }
    return wl_c ^ 0xFFFFFFFF;
}

// ---- the same on every board (lib\net.c uses them)

// the start of the name of the board that net.c makes from its MAC when the console keeps none ("pico2w-789a")
const char *wifi_name_prefix() {
    return "pico2w-";
}

// the WiFi service gets the address by DHCP itself: not here, net.c asks DHCP (dhcp_run): 0
int wifi_dhcp_by_service() {
    return 0;
}

// the addresses of DHCP of the service: none here (wifi_dhcp_by_service): 0
int wifi_addresses(char *wl_p) {
    return 0;
}

// a port for UDP packets of others (udp_listen of net.c): the board sees every packet anyway; 0
int wifi_udp_listen(int wl_port) {
    return 0;
}
