// The WiFi of the ESP32-S3 for C programs, for include "wifi.c": the entries of the WiFi service
// (wlan/wlansvc.asm, assembled as wlansvc_s3.asm), which runs next to wlan.rom on core 1 (the second core) while the
// program runs on core 0. Each entry is called windowed, as the ROM's functions: 0 or an error (an esp_err_t of
// ESP-IDF, or WIFI_E_* below). The functions are the ones of lib\esp32\wifi.c (the ESP32); the addresses and the
// loading of the WiFi package are the ones of the S3 (as abelle\lib\esp32s3\wifi.abel).
//
// The program loads the service itself: its first wifi_ call reads the WiFi package in the flash of the board (from
// 0x100000: the library, the parts of wlan.rom for the RAM and wlansvc, which Asmonite writes there when a program with
// this file starts, or Board Manager > Install WiFi) and puts the parts for the RAM into their place
// (wifi_start). Not when the service runs already (core 1 has its clock and the service its mark "WSVC" at
// 0x403A001C: a program before it in the console started it). So a program runs alike by run or boot in the console
// and under the debugger (F9): the debugger stops core 0 only, the WiFi on core 1 goes on. The program must end below
// 0x403A0000 (its code) and 0x3FCB0000 (its data), where the service, wlan.rom and the heap of the WiFi start.
//
// The WiFi runs on core 1 all the time: frames that come go into a ring of the service (6 frames) until wifi_recv
// takes them.
//
// The names of the parameters and local variables here begin with wl_: in cBelle a local may not have the name of a
// global of the program that includes this file.

// the entries of the service (wifi_start loads it first)
#pragma at 0x403A0008
int wsvc_on();
#pragma at 0x403A000C
int wsvc_off();
#pragma at 0x403A0010
int wsvc_scan(char *buf, int max);
#pragma at 0x403A0014
int wsvc_trace(int on);
#pragma at 0x403A0018
int wsvc_wait(int ms);
#pragma at 0x403A0024
int wsvc_connect(char *ssid, char *password);
#pragma at 0x403A0028
int wsvc_status();
#pragma at 0x403A002C
int wsvc_send(char *frame, int n);
#pragma at 0x403A0030
int wsvc_recv(char *buf, int max, int ms);
#pragma at 0x403A0034
int wsvc_mac(char *buf);
#pragma at 0x403A0038
int wsvc_disconnect();
#pragma at 0x403A003C
int wsvc_summary();
#pragma at 0x403A0040
int wsvc_millis();
#pragma at 0x403A0060  // version 10 of the service
int wsvc_set_ip(char *p);
#pragma at 0x403A0048  // PBKDF2-SHA1, on this core
int wsvc_pmk(char *pw, char *salt, int n, char *key);
#pragma at 0x403A0064
int wsvc_get_ip(char *p);

enum {
    WIFI_E_LINK = 0x7F6,  // wifi_connect: the access point said no (the reason in wifi_status)
    WIFI_E_TIME = 0x7F7,  // wifi_connect: nothing came in 15 seconds
    WIFI_E_CORE1 = 0x7F8,  // core 1 did not start
    WIFI_E_FILES = 0x7F9,  // the WiFi package is not on the board (or it is damaged)
    WIFI_E_NONET = 0x7FA  // wifi_connect_saved: the board keeps no network (wlan set in the console)
};

// a network of wifi_scan
enum {
    WIFI_REC = 48,
    WIFI_BSSID = 0,  // 6 bytes
    WIFI_CHANNEL = 6,
    WIFI_RSSI = 7,  // signed: 0xC0 is -64 dBm
    WIFI_AUTH = 8,  // 0 open, 1 WEP, 2 WPA, 3 WPA2, 4 WPA/WPA2, 5 WPA2 Enterprise, 6 WPA3, 7 WPA2/WPA3, ...
    WIFI_SSID = 12  // up to 32 bytes and a 0
};

// ---------- the entries for the program ----------

// the WiFi on as a station (the first time it sets everything up: about a second)
int wifi_start();
int wifi_on() {
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    return wsvc_on();
}

// the WiFi off (the radio sleeps)
int wifi_off() {
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    return wsvc_off();
}

// a scan of all channels (the WiFi on if it is not): up to wl_max networks into wl_buf, WIFI_REC bytes each; the
// number found, or minus the error
int wifi_scan(char *wl_buf, int wl_max) {
    if (wifi_start() != 0)
        return -WIFI_E_FILES;
    return wsvc_scan(wl_buf, wl_max);
}

// 1: the service shows each call of its OS layer over the USB port of the chip, 0: it says nothing; the value before
int wifi_trace(int wl_on) {
    if (wifi_start() != 0)
        return 0;
    return wsvc_trace(wl_on);
}

// waits wl_ms milliseconds (the WiFi runs on core 1 meanwhile, as always)
int wifi_wait(int wl_ms) {
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    return wsvc_wait(wl_ms);
}

// a connection to the network wl_ssid (the WiFi on if it is not): open (password "") or WPA2 (the password; first
// its key, about 1.5 seconds): 0 when the station is connected, WIFI_E_LINK when the access point said no (the
// reason in wifi_status), WIFI_E_TIME when nothing came in 15 seconds, else the error
int wifi_connect(char *wl_ssid, char *wl_password) {
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    return wsvc_connect(wl_ssid, wl_password);
}

// bit 0: the station is connected; bits 15..8: the reason of the last disconnection (wifi_err_reason_t of ESP-IDF);
// bits 23..16: the state of WPA2 (4: the keys are in); bit 24: the console keeps it connected in the background (it
// connects again after a loss), bit 25: it is trying now
int wifi_status() {
    if (wifi_start() != 0)
        return 0;
    return wsvc_status();
}

// an Ethernet frame (destination, source, type, data; no FCS) of wl_n bytes through the station; 0 or the error
int wifi_send(char *wl_frame, int wl_n) {
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    return wsvc_send(wl_frame, wl_n);
}

// the next frame the station received (up to wl_max bytes of it into wl_buf), waiting for one up to wl_ms
// milliseconds; its length (it may be more than wl_max), 0 when none came
int wifi_recv(char *wl_buf, int wl_max, int wl_ms) {
    if (wifi_start() != 0)
        return 0;
    return wsvc_recv(wl_buf, wl_max, wl_ms);
}

// the MAC of the station into the 6 bytes at wl_buf; 0
int wifi_mac(char *wl_buf) {
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    return wsvc_mac(wl_buf);
}

// the connection ended; 0 or the error
int wifi_disconnect() {
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    return wsvc_disconnect();
}

// at the end of a program: when the console keeps the station connected in the background (bit 24 of wifi_status:
// wlan set, not wlan off), nothing: the connection stays for the console and the next program; else the WiFi off
// (wifi_off). 0 or the error
int wifi_done() {
    if (wifi_start() != 0)
        return 0;
    if ((wsvc_status() & 0x1000000) != 0)
        return 0;
    return wsvc_off();
}

// over the USB port of the chip: how often each function of the OS layer was called, the free heap, the interrupts; 0
int wifi_summary() {
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    return wsvc_summary();
}

// the milliseconds since the WiFi was on the first time (the timer of the service; after 49 days 0 again). Without
// the service (WIFI_E_FILES) they come from the cycles of the core, so a loop that waits on them still ends.
int wl_soft_millis();
int wifi_millis() {
    if (wifi_start() != 0)
        return wl_soft_millis();
    return wsvc_millis();
}

// the IPv4 address of the board (the 4 bytes at wl_p; 0: none) to the service: from now on it answers an ARP
// request for it and a ping to it itself, on core 1, also while the program reads no frames (and the console
// after the program); dhcp_run of net.c calls it. 0, -1 when the service on the board is older (version
// 10 has it: Asmonite puts its own on the board)
unsigned *wl_svc = (unsigned *)0x3FCB0000;  // the head of the service (0x403A0000 on the bus of the instructions): [7] "WSVC", [8] the version, [26] the pings
int wifi_set_ip(char *wl_p) {
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    if (wl_svc[8] < 10)
        return -1;
    return wsvc_set_ip(wl_p);
}

// the address the service answers for into the 4 bytes at wl_p (zeros: none): 1 when it has one, else 0
int wifi_get_ip(char *wl_p) {
    if (wifi_start() != 0 || wl_svc[8] < 10)
        return 0;
    return wsvc_get_ip(wl_p);
}

// how many pings (echo requests to the board) the service answered since it was loaded, for example to flash the LED at
// each one; -1 when the service on the board is older (version 11 has it: Board Manager, Install WiFi)
int wifi_pings() {
    if (wifi_start() != 0 || wl_svc[8] < 11)
        return -1;
    return (int)wl_svc[26];
}

// a connection to the network the board keeps (wlan set in the console keeps its name and its key, not the
// password): 0 when the station is connected, else as wifi_connect; WIFI_E_NONET when the board keeps none. When the
// console connects to it in the background already (it does so from its start, unless wlan off), the program waits
// for that connection, up to 60 s (after a reset of the board the access point may take 30 to 40 s)
char wl_name_buf[36];
char wl_key_buf[68];
int wifi_saved(char *wl_name, char *wl_key);
int wifi_wait_connected(int wl_ms);
int wifi_connect_saved() {
    if (wifi_saved(wl_name_buf, wl_key_buf) == 0)
        return WIFI_E_NONET;
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    if ((wifi_status() & 0x1000000) != 0)
        return wifi_wait_connected(60000);
    return wifi_connect(wl_name_buf, wl_key_buf);
}

// waits up to wl_ms milliseconds until the station is connected (the console connects in the background): 0, else
// WIFI_E_TIME
int wifi_wait_connected(int wl_ms) {
    if (wifi_start() != 0)
        return WIFI_E_FILES;
    int wl_t0 = wifi_millis();
    while ((wifi_status() & 1) == 0) {
        if (wifi_millis() - wl_t0 > wl_ms)
            return WIFI_E_TIME;
        wifi_wait(20);
    }
    return 0;
}

// the name of the network the board keeps, "(none: wlan set in the console)" when it keeps none
const char *wifi_saved_name() {
    if (wifi_saved(wl_name_buf, wl_key_buf) == 0)
        return "(none: wlan set in the console)";
    return wl_name_buf;
}

// the network the board keeps: its name into wl_name (up to 32 characters and a 0: 33 bytes), its key for WPA2 into
// wl_key as 64 hex digits and a 0 (65 bytes; wifi_connect takes them in place of the password), "" for an open
// network; 1 when the board keeps one, else 0
char wl_rec_in_use[128];  // the one with the higher number
int wl_best_record();
int wl_hex_digit(int wl_d);
int wifi_saved(char *wl_name, char *wl_key) {
    if (wl_best_record() == 0)
        return 0;
    int wl_n = wl_rec_in_use[12];
    if (wl_n == 0 || wl_n > 32)
        return 0;  // (a record with only the name of the board: no network)
    int wl_i = 0;
    for (wl_i = 0; wl_i < wl_n; wl_i++)
        wl_name[wl_i] = wl_rec_in_use[16 + wl_i];
    wl_name[wl_n] = 0;
    wl_key[0] = 0;
    if ((wl_rec_in_use[8] & 1) != 0)
        return 1;
    for (wl_i = 0; wl_i < 32; wl_i++) {
        wl_key[2 * wl_i] = wl_hex_digit(wl_rec_in_use[48 + wl_i] >> 4);
        wl_key[2 * wl_i + 1] = wl_hex_digit(wl_rec_in_use[48 + wl_i] & 15);
    }
    wl_key[64] = 0;
    return 1;
}

// the name of the board (name set in the console: up to 31 characters and a 0, so 32 bytes) into wl_s: 1, or 0 and
// wl_s empty when it has none (then net.c takes the one of the MAC)
int wifi_board_name(char *wl_s) {
    wl_s[0] = 0;
    if (wl_best_record() == 0 || wl_rec_in_use[80] == 0)
        return 0;
    for (int wl_i = 0; wl_i < 31; wl_i++)
        wl_s[wl_i] = wl_rec_in_use[80 + wl_i];
    wl_s[31] = 0;
    return 1;
}

// a password for telnet set on the board (passwd set in the console: 12 bytes of its key at +112 of the record)? 1,
// else 0 (then telnetd lets everyone in)
int wifi_login_set() {
    if (wl_best_record() == 0)
        return 0;
    for (int wl_i = 0; wl_i < 12; wl_i++) {
        if (wl_rec_in_use[112 + wl_i] != 0)
            return 1;
    }
    return 0;
}

// the password wl_p (a 0 at its end) the one of passwd set? 1, else 0. It makes the key as the console does
// (PBKDF2-SHA1
// with the MAC of the board as its salt, by wifi_pmk of the service): about 2 seconds, a brake for one who tries many
char wl_mac6[8];  // the MAC: the salt of the password for telnet
char wl_pmk_out[32];  // its key
int wifi_login_check(char *wl_p) {
    if (wifi_start() != 0 || wl_best_record() == 0)
        return 0;
    wsvc_mac(wl_mac6);
    if (wsvc_pmk(wl_p, wl_mac6, 6, wl_pmk_out) != 0)
        return 0;
    int wl_ok = 1;
    int wl_i = 0;
    for (wl_i = 0; wl_i < 12; wl_i++) {
        if (wl_pmk_out[wl_i] != wl_rec_in_use[112 + wl_i])
            wl_ok = 0;
    }
    for (wl_i = 0; wl_i < 32; wl_i++)
        wl_pmk_out[wl_i] = 0;
    return wl_ok;
}

// the valid record with the higher number into wl_rec_in_use: 1, or 0 when there is none
char wl_rec[128];  // a record read from the flash
unsigned wl_record(int wl_at);
int wl_best_record() {
    unsigned wl_best = 0;
    for (int wl_s = 0; wl_s < 2; wl_s++) {
        unsigned wl_no = wl_record(0xFE000 + wl_s * 4096);
        if (wl_no > wl_best) {
            wl_best = wl_no;
            for (int wl_i = 0; wl_i < 128; wl_i++)
                wl_rec_in_use[wl_i] = wl_rec[wl_i];
        }
    }
    return wl_best != 0;
}

// a sentence for an error of the functions above (for the output of a program)
const char *wifi_error_text(int wl_r) {
    if (wl_r < 0)
        wl_r = 0 - wl_r;
    if (wl_r == 0)
        return "no error";
    if (wl_r == WIFI_E_FILES)
        return "the WiFi package is not on the board: F9 in Asmonite writes it (by hand: Board Manager > Install WiFi)";
    if (wl_r == WIFI_E_NONET)
        return "the board keeps no WiFi network: wlan set in the console";
    if (wl_r == WIFI_E_LINK)
        return "the access point said no (the password? the reason in wifi_status)";
    if (wl_r == WIFI_E_TIME)
        return "no answer of the access point within 15 s (its name? in reach?)";
    if (wl_r == WIFI_E_CORE1)
        return "the second core of the ESP32-S3 did not start";
    if (wl_r == 0x101)
        return "no memory left (ESP_ERR_NO_MEM)";
    if (wl_r == 0x300A)
        return "the name of the network is not valid (ESP_ERR_WIFI_SSID)";
    if (wl_r == 0x300B)
        return "the password is not valid (ESP_ERR_WIFI_PASSWORD; WPA2: 8 to 63 characters)";
    if (wl_r >= 0x3000 && wl_r < 0x3100)
        return "an error of the WiFi (ESP_ERR_WIFI_..., see esp_wifi.h)";
    return "an error (esp_err_t of ESP-IDF)";
}

// ---------- the service out of the WiFi package of the board ----------

int wifi_ready = 0;  // wifi_start was done: 1 the service runs, 2 the package is not there

// the service runs already, or its parts are loaded out of the WiFi package now: 0, else WIFI_E_FILES. A failure is
// kept: the next calls do not look into the flash again (each look checks the CRC of the parts)
int wl_running();
void wl_flash_init();
int wl_package();
int wifi_start() {
    if (wifi_ready == 1)
        return 0;
    if (wifi_ready == 2)
        return WIFI_E_FILES;
    if (wl_running() == 0) {
        wl_flash_init();
        if (wl_package() != 0) {
            wifi_ready = 2;
            return WIFI_E_FILES;
        }
    }
    wifi_ready = 1;
    return 0;
}

// milliseconds from the cycles of the core (CCOUNT, which wraps after 2^32 cycles: about 27 s at 160 MHz; each call
// adds what passed since the one before) and the cycles in a microsecond the ROM knows (esp32s3.rom.ld of ESP-IDF)
#pragma at 0x40001BCC  // xthal_get_ccount
unsigned wl_ccount();
#pragma at 0x40001A40  // ets_get_cpu_frequency
unsigned wl_cpu_mhz();
unsigned wl_cc_last = 0;
unsigned wl_cc_rest = 0;
int wl_cc_ms = 0;

int wl_soft_millis() {
    unsigned wl_now = wl_ccount();
    unsigned wl_mhz = wl_cpu_mhz();
    if (wl_mhz == 0)
        wl_mhz = 40;
    wl_cc_rest = wl_cc_rest + (wl_now - wl_cc_last);
    wl_cc_last = wl_now;
    wl_cc_ms = wl_cc_ms + (int)(wl_cc_rest / (wl_mhz * 1000));
    wl_cc_rest = wl_cc_rest % (wl_mhz * 1000);
    return wl_cc_ms;
}

unsigned *wl_core1 = (unsigned *)0x600C0000;  // SYSTEM_CORE_1_CONTROL_0: bit 1 the clock of core 1
unsigned *wl_legacy = (unsigned *)0x3FCEFFE4;  // rom_spiflash_legacy_data of the ROM: the address of the data of the
                                               // flash (+4 the size of the flash)
unsigned *wl_ram = (unsigned *)0x3FC88000;  // the room of the programs up to the console (0x3FCD0000 = 0x403C0000)
// buffers while the service is not there: in its buffers (WLAN_RAM of wlansvc_s3.asm, 0x3FCDF000, above the console)
enum {
    WL_HEAD = 0x3FCDF800,  // the head of the WiFi package (56 bytes)
    WL_HDR = 0x3FCDF900,  // the head of a program (24 bytes) and of a segment (8 bytes)
    WL_CHUNK = 0x3FCDFA00  // a piece of a segment (1 KB)
};
unsigned *wl_head = (unsigned *)0x3FCDF800;
unsigned *wl_hdr = (unsigned *)0x3FCDF900;
unsigned *wl_chunk = (unsigned *)0x3FCDFA00;
// the WiFi package in the flash (Asmonite writes it: src\asmonite\WifiPackage.pas). Its head at 0x1F0000: "AWP1", the
// chip (9 the ESP32-S3), the hash, 3 parts, for each part its address, length and CRC-32 (the library at 0x100000, the
// parts of wlan.rom for the RAM, wlansvc; the last two are images as Asmonite writes programs), the CRC-32 of the head
enum {
    WL_PACK = 0x1F0000,
    WL_CHIP = 9
};

#pragma at 0x40000AEC  // esp_rom_spiflash_attach
int wl_flash_attach(int spiconfig, int legacy);
#pragma at 0x40000A20  // esp_rom_spiflash_read: 0 = done
int wl_flash_read(int addr, char *buf, int n);

int wl_running() {
    return (wl_core1[0] & 2) != 0 && wl_svc[7] == 0x43565357;
}

// the flash ready for the functions of the ROM (as the console does it): attached, its size as its JEDEC id tells it
// (4 to 16 MB, else 4 MB): the file system reaches to the end of the flash, its files may lie above 4 MB. The ROM
// keeps the size in its data of the flash, the word at +4
unsigned wl_flash_size();
void wl_flash_init() {
    unsigned *wl_sz = (unsigned *)(wl_legacy[0] + 4);
    if (wl_sz[0] < 0x400000)
        wl_sz[0] = 0x400000;
    wl_flash_attach(0, 0);
    unsigned wl_size = wl_flash_size();
    wl_sz = (unsigned *)(wl_legacy[0] + 4);
    if (wl_sz[0] < wl_size)
        wl_sz[0] = wl_size;
}

// the size of the flash from its JEDEC id (the command 0x9F through SPI1, as esptool flash_id and the console do it):
// 4 to 16 MB, else 4 MB
unsigned *wl_spi1 = (unsigned *)0x60002000;
// the size of the flash in bytes (4 to 16 MB) as the ROM knows it: the console sets it at its start, wifi_start too
// when it loads the service. A program asks here, not the flash: while the WiFi runs on core 1 (its code in the flash),
// a command to the flash through SPI1 can break a read of that code
int wifi_flash_size() {
    wifi_start();
    unsigned *wl_sz = (unsigned *)(wl_legacy[0] + 4);
    return (int)wl_sz[0];
}

unsigned wl_flash_size() {
    unsigned wl_user = wl_spi1[0x18 / 4];
    unsigned wl_user2 = wl_spi1[0x20 / 4];
    unsigned wl_ctrl = wl_spi1[0x08 / 4];
    wl_spi1[0x08 / 4] = (unsigned)(1 << 21);  // SPI_MEM_CTRL: WP_REG only (not the DIO mode of the reads)
    wl_spi1[0x28 / 4] = 24 - 1;  // SPI_MEM_MISO_DLEN: 24 bits
    wl_spi1[0x18 / 4] = (unsigned)((1 << 31) | (1 << 28));  // SPI_MEM_USER: COMMAND, MISO
    wl_spi1[0x20 / 4] = (unsigned)((7 << 28) | 0x9F);  // SPI_MEM_USER2: 8 bits of command, 0x9F
    wl_spi1[0x58 / 4] = 0;
    wl_spi1[0] = (unsigned)(1 << 18);  // SPI_MEM_CMD: USR
    int wl_n = 0;
    while ((wl_spi1[0] & (unsigned)(1 << 18)) != 0 && wl_n < 100000)
        wl_n++;
    int wl_pow = (int)(wl_spi1[0x58 / 4] >> 16) & 255;
    wl_spi1[0x18 / 4] = wl_user;
    wl_spi1[0x20 / 4] = wl_user2;
    wl_spi1[0x08 / 4] = wl_ctrl;
    if (wl_pow < 0x16 || wl_pow > 0x18)
        return 0x400000;
    return (unsigned)1 << wl_pow;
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

// the head of the WiFi package valid (for this chip), and its two parts for the RAM (wlan.rom, wlansvc) checked by
// their CRC-32 and in their place: 0, else 1
unsigned wl_flash_crc(int wl_src, int wl_n);
int wl_load(int wl_start, int wl_size);
int wl_package() {
    if (wl_flash_read(WL_PACK, (char *)WL_HEAD, 56) != 0)
        return 1;
    if (wl_head[0] != 0x31505741 || wl_head[1] != WL_CHIP || wl_head[3] != 3)
        return 1;
    if (wl_crc(0, (char *)WL_HEAD, 52) != wl_head[13])
        return 1;
    for (int wl_p = 1; wl_p < 3; wl_p++) {
        int wl_at = (int)wl_head[4 + 3 * wl_p];
        int wl_len = (int)wl_head[5 + 3 * wl_p];
        if (wl_flash_crc(wl_at, wl_len) != wl_head[6 + 3 * wl_p])
            return 1;
        if (wl_load(wl_at, wl_len) != 0)
            return 1;
    }
    return 0;
}

// the CRC-32 of wl_n bytes of the flash from wl_src (0 when the flash could not be read)
unsigned wl_flash_crc(int wl_src, int wl_n) {
    unsigned wl_c = 0;
    int wl_done = 0;
    while (wl_done < wl_n) {
        int wl_k = wl_n - wl_done;
        if (wl_k > 1024)
            wl_k = 1024;
        if (wl_flash_read(wl_src + wl_done, (char *)WL_CHUNK, (wl_k + 3) / 4 * 4) != 0)
            return 0;
        wl_c = wl_crc(wl_c, (char *)WL_CHUNK, wl_k);
        wl_done += wl_k;
    }
    return wl_c;
}

// wl_n bytes of the flash from wl_src into the room of the programs, from its word wl_idx; 0, or 1 when the flash
// could not be read
int wl_copy(int wl_src, int wl_n, int wl_idx) {
    int wl_done = 0;
    while (wl_done < wl_n) {
        int wl_k = wl_n - wl_done;
        if (wl_k > 1024)
            wl_k = 1024;
        if (wl_flash_read(wl_src + wl_done, (char *)WL_CHUNK, wl_k) != 0)
            return 1;
        for (int wl_w = 0; wl_w < wl_k / 4; wl_w++)
            wl_ram[wl_idx + wl_w] = wl_chunk[wl_w];
        wl_idx += wl_k / 4;
        wl_done += wl_k;
    }
    return 0;
}

// a part of the WiFi package (wl_size bytes of the flash from wl_start), a program (as Asmonite writes it: 0xE9, the
// number of the segments, the entry, then each segment with its address and length): its segments for the RAM into
// their place, whether on the bus of the instructions (0x40378000 .. 0x403BFFFF) or of the data (the same RAM as
// 0x3FC88000 .. 0x3FCCFFFF); the ones for the flash (IROM 0x42000000 .., DROM 0x3C000000 ..) left out, they are in the
// flash already. 0, or 1 when it is not such a program
int wl_load(int wl_start, int wl_size) {
    if (wl_size < 24)
        return 1;
    if (wl_flash_read(wl_start, (char *)WL_HDR, 24) != 0)
        return 1;
    if ((wl_hdr[0] & 0xFF) != 0xE9)
        return 1;
    int wl_segs = (int)(wl_hdr[0] >> 8) & 0xFF;
    int wl_pos = 24;
    unsigned wl_a = 0;
    for (int wl_s = 0; wl_s < wl_segs; wl_s++) {
        if (wl_pos + 8 > wl_size)
            return 1;
        if (wl_flash_read(wl_start + wl_pos, (char *)(WL_HDR + 24), 8) != 0)
            return 1;
        wl_a = wl_hdr[6];
        int wl_n = (int)wl_hdr[7];
        wl_pos += 8;
        if ((wl_n & 3) != 0 || wl_pos + wl_n > wl_size)
            return 1;
        if (wl_a >= 0x40378000 && wl_a + (unsigned)wl_n <= 0x403C0000) {
            if (wl_copy(wl_start + wl_pos, wl_n, (int)(wl_a - 0x40378000) / 4) != 0)
                return 1;
        } else {
            if (wl_a >= 0x3FC88000 && wl_a + (unsigned)wl_n <= 0x3FCD0000) {
                if (wl_copy(wl_start + wl_pos, wl_n, (int)(wl_a - 0x3FC88000) / 4) != 0)
                    return 1;
            } else {
                if (wl_a < 0x3C000000 || (wl_a >= 0x3E000000 && wl_a < 0x42000000) || wl_a >= 0x44000000)
                    return 1;
            }
        }
        wl_pos += wl_n;
    }
    return 0;
}

// ---------- the network the board keeps (wlan set in the console) ----------

// The console keeps it in two sectors below the WiFi package, 0xFE000 and 0xFF000 (boards/esp32s3/console.asm,
// cred_load): the valid record with the higher number counts. A record (128 bytes): +0 "AWN1", +4 the number, +8 bit 0:
// an open network, +12 the length of the name, +16 the name (32 bytes), +48 the key (32 bytes), +80 the name of the
// board
// (name set: up to 31 characters and a 0; 0: none), +112 the password for telnet (12 bytes of its key; zeros:
// none), +124 the CRC-32 of the bytes before it; the length 0 at +12: only
// the name, no network
#pragma at 0x403C0828  // flash_read of the console
int wl_con_flash_read(unsigned wl_address, char *wl_buf, int wl_count);

// the record in the sector at wl_at: its number when it is valid, else 0. While the service runs on core 1 through the
// console (it parks core 1 for the flash), else by the ROM
unsigned wl_word(char *wl_p, int wl_i);
unsigned wl_record(int wl_at) {
    if (wl_running()) {
        if (wl_con_flash_read((unsigned)wl_at, wl_rec, 128) != 0)
            return 0;
    } else {
        wl_flash_init();
        if (wl_flash_read(wl_at, wl_rec, 128) != 0)
            return 0;
    }
    if (wl_word(wl_rec, 0) != 0x314E5741)
        return 0;
    if (wl_crc(0, wl_rec, 124) != wl_word(wl_rec, 124))
        return 0;
    return wl_word(wl_rec, 4);
}

// the word at wl_p + wl_i (little-endian)
unsigned wl_word(char *wl_p, int wl_i) {
    return (unsigned)wl_p[wl_i] | ((unsigned)wl_p[wl_i + 1] << 8) | ((unsigned)wl_p[wl_i + 2] << 16) | ((unsigned)wl_p[wl_i + 3] << 24);
}

// the hex digit of wl_d (0 .. 15)
int wl_hex_digit(int wl_d) {
    if (wl_d < 10)
        return 48 + wl_d;
    return 87 + wl_d;
}

// ---- the same on every board (lib\net.c uses them)

// the start of the name of the board that net.c makes from its MAC when the console keeps none ("esp32s3-789a")
const char *wifi_name_prefix() {
    return "esp32s3-";
}

unsigned *wl_rng = (unsigned *)0x6003507C;  // RNG_DATA_REG: random numbers (true ones while the radio runs)

// a random number
unsigned wifi_random() {
    return wl_rng[0];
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
