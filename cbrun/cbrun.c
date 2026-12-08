// cbrun: a program of cbelle onto a board and started, from the PC over the USB port of the board: the ESP32,
// ESP32-S3, ESP32-C3, ESP32-S31, Pico and Pico 2. On Windows, Linux and macOS, from one source (cbrun is written in
// the C of cBelle and translated by cbelle):
//
//   cbelle cbrun/cbrun.c cbrun/cbrun.exe -I lib/windows -I lib                        Windows
//   cbelle cbrun/cbrun.c cbrun/cbrun --target linux-x64 -I lib/linux -I lib          Linux (linux-x86, -arm, -arm64)
//   cbelle cbrun/cbrun.c cbrun/cbrun --target macos-arm64 -I lib/macos -I lib        macOS (macos-x64; then on the
//                                                                                     Mac: codesign -s - cbrun/cbrun)
//
// Once per board: the console of Asmonite onto it (it gives the programs print, millis, the pins, files, WiFi):
//
//   cbrun prepare COM14 esp32 [folder] [--force]       esp32, esp32s3, esp32c3, esp32s31, pico, pico2
//
// Then a program, translated with its map, into the RAM or into the flash:
//
//   cbelle blink.c blink --map blink.map --target esp32 -I lib/esp32 -I lib
//   cbrun COM14 blink [args]       into the RAM and started (a reset of the board ends it), args for args()
//   cbrun COM14 blink --boot       as a file into the flash of the board, the program after every reset, started
//
// With --board pico2 (cbrun --board pico2 COM5 blink) cbrun ends when the board at the port is another one: the consoles
// of the Pico, the Pico 2, the ESP32-C3 and the ESP32-S31 name their board (packet H). cbrun prepare checks it too.
// Then what the board writes comes here, until Ctrl+C (the program on the board goes on). The port: COM14 on
// Windows, /dev/ttyUSB0 or /dev/ttyACM0 on Linux, /dev/cu.usbserial-0001 or /dev/cu.usbmodem1101 on macOS.
//
// The map says where the pieces of the file go (its lines "load <address> <offset> <length>": the code, and on the
// ESP32 and the ESP32-S3 the data); a program starts at the beginning of its code. The address of the code tells the
// board: 0x2000.... a Pico or a Pico 2 (their console is a USB device: DTR on, else it sends nothing), else one of
// the ESP32 family (DTR and RTS off: on the ESP32 they reach EN and GPIO 0, on the others they reset the chip over
// its USB JTAG).
//
// The consoles take packets: STX (2), the command, the length of the data (16 bits), the data, the CRC-32 of the
// command, the length and the data (little endian). They answer with a packet k (done) or e and a text (what went
// wrong). P: the console answers; R address bytes: up to 1024 bytes (whole words) into the RAM; E entry [args]: the
// start; O name length crc, W offset bytes, C: a file into the flash (C reads it back and checks it); B name: the
// program after a reset; X name: a program of the files started. A name is a field of 20 bytes.
//
// cbrun prepare, the ESP boards: the console is the file <folder>/<board>.img (without a folder: consoles, else
// cbrun/consoles; made by conimage of Asmonite, under the MIT license). When a console answers on the port and
// packet K gives the CRC of this one for its room in the flash, it stays (--force writes it anyway). Else the boot ROM
// of the chip writes it into the flash: a reset into its download mode over DTR and RTS, then its commands in SLIP
// frames (C0 ... C0, C0 as DB DC, DB as DB DD): 0, the command, the length of the data (16 bits), a checksum (32
// bits), the data; the answer 1, the command, the length, a value (32 bits), the data with the status at their end
// (4 bytes: 0 = done, else the error in the second). No stub of esptool, no compression, 115200 baud. Then over the
// console: a file system when there is none (packet M), help.txt from <folder>/<board>.help when the board does not
// have it already.
//
// cbrun prepare, the Picos: the console as <folder>/<board>.uf2 onto the drive of the USB boot (BOOTSEL): a Pico with
// the console gets there by 1200 baud at its port, one without it is plugged in with BOOTSEL held. A Pico W also gets
// the files of its WiFi chip (<folder>/infineon). The port - (cbrun prepare - pico) is for a Pico in its USB boot whose
// port is not known yet: cbrun writes the console and ends; then cbrun prepare at the new port does the files. On
// macOS the program that runs cbrun (the Terminal, VS Code) needs the access to removable volumes: macOS asks once.
//
// cbrun debug <port> <board> is a bridge for a debugger (the extension for VS Code): stdin to the port, the port to
// stdout; the debugger loads the program and speaks with the debug monitor of the console itself.
#include "console.c"

#ifdef __wasm__
// In the browser (cbrun.wasm, the page of web/): the page serves the port with Web Serial (web/serial.mjs). Each of
// these may wait for the port (the page lets cbrun wait with JSPI); Stop on the page ends cbrun in serial_read.
#pragma import serial
int serial_open(int baud);                  // the port the user chose, opened at baud: 1, else 0
void serial_close();
int serial_read(char *buf, int n, int ms);  // the bytes that came (up to n), waits up to ms for the first one
void serial_write(char *buf, int n);
void serial_lines(int dtr, int rts);        // DTR and RTS at the same moment; -1: as it is
void serial_purge();                        // what came and was not read yet is left out
void serial_sleep(int ms);
#else
#ifdef _WIN32
#pragma import kernel32.dll
int GetCommState(unsigned h, char *dcb);
int SetCommState(unsigned h, char *dcb);
int SetCommTimeouts(unsigned h, unsigned *t);
int EscapeCommFunction(unsigned h, unsigned f);
int PurgeComm(unsigned h, unsigned f);
void Sleep(unsigned ms);
unsigned GetLogicalDrives();
unsigned GetDriveTypeA(char *root);
unsigned SetErrorMode(unsigned mode);
#else
int tcgetattr(int fd, char *t);
int tcsetattr(int fd, int when, char *t);
void cfmakeraw(char *t);
int cfsetspeed(char *t, unsigned speed);
int tcflush(int fd, int queue);
#ifdef __APPLE__
// the request is an unsigned long (64 bits): as an unsigned of 32 bits cbelle passes 0x8004746C with its sign
// (0xFFFFFFFF8004746C), and macOS answers ENOTTY (Linux takes the low 32 bits only)
int ioctl(int fd, unsigned long long request, ...);
#else
int ioctl(int fd, unsigned request, ...);
#endif
int usleep(unsigned us);
#endif
#endif

// the numbers of the libc for the port: open (O_RDWR | O_NOCTTY | O_NONBLOCK), the speed (115200, 9600, 1200), where
// c_cflag is in a struct termios and its bits CLOCAL and CREAD, HUPCL, TCIFLUSH, TIOCMBIS and TIOCMBIC (DTR 2, RTS 4
// on both)
#ifdef __APPLE__
#define TTY_OPEN 0x20006
#define TTY_SPEED 115200
#define TTY_SPEED_OTHER 9600
#define TTY_SPEED_BOOT 1200
#define TTY_CFLAG 16
#define TTY_LOCAL_READ 0x8800
#define TTY_HANG_UP 0x4000
#define TTY_FLUSH_IN 1
#define TTY_LINES_ON 0x8004746CULL
#define TTY_LINES_OFF 0x8004746BULL
#define TTY_LINES_SET 0x8004746DULL
#else
#define TTY_OPEN 0x902
#define TTY_SPEED 4098
#define TTY_SPEED_OTHER 13
#define TTY_SPEED_BOOT 9
#define TTY_CFLAG 8
#define TTY_LOCAL_READ 0x880
#define TTY_HANG_UP 0x400
#define TTY_FLUSH_IN 0
#define TTY_LINES_ON 0x5416
#define TTY_LINES_OFF 0x5417
#define TTY_LINES_SET 0x5418
#endif

enum {
    PIECE = 1024,       // the bytes of a packet R or W
    ANSWER_ROOM = 8192, // the data of an answer at most (L: 28 bytes a file)
    FILE_ROOM = 262144,
    MAP_ROOM = 262144,
    MAX_SEGMENTS = 8,
    NAME_FIELD = 20
};

char program[FILE_ROOM];        // the file of cbelle
char image[FILE_ROOM + 64];     // the program as a file for the console (--boot)
char map_text[MAP_ROOM];        // its map
char port_name[72];             // \\.\COM14, /dev/ttyACM0
int no_port = 0;                // cbrun prepare - pico: a Pico in its USB boot, the port of its console not known yet
char file_name[200];
char map_name[204];
char name_field[NAME_FIELD];    // the name of the file on the board
int boot = 0;                   // --boot
char run_args[256];             // the arguments for the program
int run_args_length = 0;

unsigned seg_address[MAX_SEGMENTS];
int seg_offset[MAX_SEGMENTS];
int seg_length[MAX_SEGMENTS];
int seg_count = 0;
int pico = 0;                   // a Pico or a Pico 2

unsigned port = 0;
char dcb[28];                   // the DCB of Windows: its length, the rate, the flags, ... the byte size at 18
unsigned timeouts[5];           // COMMTIMEOUTS
char done_count[4];

unsigned crc_table[256];
char packet[PIECE + 32];        // a packet that goes
char data[PIECE + 24];          // the data of a packet that goes
char answer[ANSWER_ROOM + 32];  // a packet that came: the command, the length (2 bytes), the data
int answer_length = 0;
char in_bytes[256];
char behind[256];               // what came behind the last answer in the same read (the first output of a program)
int behind_count = 0;
int in_pos = 0;                 // the boot ROM: the next byte of in_bytes to look at, how many there are
int in_count = 0;
int line_dtr = 0;               // DTR as cbrun set it last
int port_is_open = 0;

// ---------- small helpers ----------

void fail(const char *text) {
    print("cbrun: ");
    println(text);
    exit(1);
}

void put32(char *p, unsigned v) {
    p[0] = (int)(v & 255);
    p[1] = (int)((v >> 8) & 255);
    p[2] = (int)((v >> 16) & 255);
    p[3] = (int)(v >> 24);
}

unsigned get32(char *p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}

void make_crc_table() {
    for (int i = 0; i < 256; i++) {
        unsigned c = (unsigned)i;
        for (int k = 0; k < 8; k++) {
            if (c & 1)
                c = (c >> 1) ^ 0xEDB88320;
            else
                c = c >> 1;
        }
        crc_table[i] = c;
    }
}

// the CRC-32 of n bytes at p (the one of zip and of the consoles)
unsigned crc32(char *p, int n) {
    unsigned c = 0xFFFFFFFF;
    for (int i = 0; i < n; i++) c = crc_table[(int)((c ^ (unsigned)p[i]) & 255)] ^ (c >> 8);
    return c ^ 0xFFFFFFFF;
}

// the text s at the end of the text d
void append(char *d, const char *s) {
    int n = 0;
    while (d[n] != 0) n++;
    int i = 0;
    while (s[i] != 0) {
        d[n + i] = s[i];
        i++;
    }
    d[n + i] = 0;
}

int same_text(const char *a, const char *b) {
    int i = 0;
    while (a[i] != 0 && a[i] == b[i]) i++;
    return a[i] == b[i];
}

// ---------- the arguments and the map ----------

// the next word of the text at p into d (at most room - 1 characters): the text behind it
char *next_word(char *p, char *d, int room) {
    while (p[0] == ' ') p = p + 1;
    int n = 0;
    while (p[0] != 0 && p[0] != ' ') {
        if (n < room - 1) {
            d[n] = p[0];
            n++;
        }
        p = p + 1;
    }
    d[n] = 0;
    return p;
}

int hex_digit(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

int pos = 0;    // where the map is read

void skip_spaces() {
    while (map_text[pos] == ' ') pos++;
}

unsigned read_hex() {
    skip_spaces();
    if (map_text[pos] == '0' && map_text[pos + 1] == 'x') pos += 2;
    unsigned v = 0;
    while (hex_digit(map_text[pos]) >= 0) {
        v = (v << 4) | (unsigned)hex_digit(map_text[pos]);
        pos++;
    }
    return v;
}

int read_decimal() {
    skip_spaces();
    int v = 0;
    while (map_text[pos] >= '0' && map_text[pos] <= '9') {
        v = v * 10 + map_text[pos] - '0';
        pos++;
    }
    return v;
}

// the lines "load <address> <offset> <length>" of the map; the one at offset 0 (the code) first
void read_map(int size) {
    pos = 0;
    while (pos < size) {
        if (map_text[pos] == 'l' && map_text[pos + 1] == 'o' && map_text[pos + 2] == 'a' && map_text[pos + 3] == 'd'
            && map_text[pos + 4] == ' ') {
            if (seg_count == MAX_SEGMENTS) fail("the map has too many lines load");
            pos += 5;
            seg_address[seg_count] = read_hex();
            seg_offset[seg_count] = read_decimal();
            seg_length[seg_count] = read_decimal();
            if (seg_length[seg_count] > 0) seg_count++;
        }
        while (pos < size && map_text[pos] != '\n') pos++;
        pos++;
    }
    if (seg_count == 0 || seg_offset[0] != 0)
        fail("the map has no line load for the code: is it the map of a program for a board?");
}

// the name of the file without its folder, as the name on the board (up to 19 characters)
void make_name_field() {
    int start = 0, i = 0;
    while (file_name[i] != 0) {
        if (file_name[i] == '\\' || file_name[i] == '/' || file_name[i] == ':') start = i + 1;
        i++;
    }
    if (i - start > NAME_FIELD - 1)
        fail("the name of the program has more than 19 characters (the board takes no more)");
    for (int k = 0; k < NAME_FIELD; k++) name_field[k] = 0;
    for (int k = start; k < i; k++) name_field[k - start] = file_name[k];
}

// ---------- the program as a file for the console (--boot) ----------

// the image of a boot ROM of Espressif, as Asmonite writes it (EspFlashImage): 0xE9, the number of segments, the
// flash mode and size, the entry; the extended header (the chip: the consoles do not check it); each segment with its
// address, its length (whole words) and its bytes; the checksum (0xEF xor all the bytes of the segments) as the last
// byte of a multiple of 16. The length of the image.
int make_image() {
    int chip = 5;                                   // ESP32-C3
    if (pico) chip = 0x81;
    else if ((seg_address[0] >> 24) == 0x2F) chip = 32;     // ESP32-S31
    else if ((seg_address[0] >> 16) == 0x4008) chip = 0;    // ESP32
    else if (seg_count > 1 && (seg_address[1] >> 16) == 0x3FCA) chip = 9;    // ESP32-S3
    for (int i = 0; i < 24; i++) image[i] = 0;
    image[0] = 0xE9;
    image[1] = seg_count;
    image[2] = 2;                                   // DIO
    image[3] = 0x20;                                // 4 MB, 40 MHz
    put32(image + 4, seg_address[0]);               // the entry: the start of the code
    image[8] = 0xEE;                                // no WP pin
    image[12] = chip;
    image[18] = 0xFF;                               // max revision
    image[19] = 0xFF;
    int n = 24, sum = 0xEF;
    for (int s = 0; s < seg_count; s++) {
        int len = (seg_length[s] + 3) / 4 * 4;
        if (n + 8 + len + 16 > FILE_ROOM + 64) fail("the program is too large");
        put32(image + n, seg_address[s]);
        put32(image + n + 4, (unsigned)len);
        n += 8;
        for (int i = 0; i < len; i++) {
            int b = 0;
            if (i < seg_length[s]) b = program[seg_offset[s] + i];
            image[n + i] = b;
            sum = sum ^ b;
        }
        n += len;
    }
    while (n % 16 != 15) {
        image[n] = 0;
        n++;
    }
    image[n] = sum;
    return n + 1;
}

// ---------- the serial port ----------

#ifdef __wasm__
// DTR and RTS both on, as on Linux: no reset of an ESP32 (EN and GPIO 0 stay high), and a Pico sends only with DTR
int try_open_port() {
    if (!serial_open(115200)) return 0;
    line_dtr = 1;
    serial_lines(1, 1);
    serial_purge();
    in_pos = 0;
    in_count = 0;
    port_is_open = 1;
    return 1;
}

void close_port() {
    if (port_is_open) serial_close();
    port_is_open = 0;
}

// open at 1200 baud and closed: the console of a Pico takes it as the sign to restart in its USB boot
void close_port_boot() {
    close_port();
    if (serial_open(1200)) serial_close();
}

int read_some() {
    return serial_read(in_bytes, 256, 20);
}

void port_write(char *p, int n) {
    serial_write(p, n);
}

void port_purge() {
    serial_purge();
    in_pos = 0;
    in_count = 0;
}

void wait_ms(int ms) {
    serial_sleep(ms);
}

void set_dtr(int on) {
    line_dtr = on;
    serial_lines(on, -1);
}

void set_rts(int on) {
    serial_lines(-1, on);
}

void set_rts_only(int on) {
    serial_lines(-1, on);
}

void set_lines(int dtr, int rts) {
    line_dtr = dtr;
    serial_lines(dtr, rts);
}
#else
#ifdef _WIN32
// the port opened: 1, or 0 when it does not open (not there, or another program has it)
int try_open_port() {
    port = CreateFileA(port_name, 0xC0000000, 0, 0, 3, 0, 0);
    if (port == 0xFFFFFFFF) return 0;
    put32(dcb, 28);
    GetCommState(port, dcb);
    put32(dcb + 4, 115200);
    put32(dcb + 8, 1);          // binary; no flow control; DTR and RTS off for now
    dcb[18] = 8;
    dcb[19] = 0;                // no parity
    dcb[20] = 0;                // one stop bit
    if (SetCommState(port, dcb) == 0) fail("the port does not take 115200 baud");
    timeouts[0] = 0xFFFFFFFF;   // a read takes what is there, waits up to 20 ms for the first byte
    timeouts[1] = 0xFFFFFFFF;
    timeouts[2] = 20;
    timeouts[3] = 0;
    timeouts[4] = 5000;
    SetCommTimeouts(port, timeouts);
    if (pico)
        EscapeCommFunction(port, 5);    // SETDTR: the console of a Pico sends only to a port with DTR
    else
        EscapeCommFunction(port, 6);    // CLRDTR
    EscapeCommFunction(port, 4);        // CLRRTS
    PurgeComm(port, 8);                 // PURGE_RXCLEAR
    in_pos = 0;
    in_count = 0;
    port_is_open = 1;
    return 1;
}

void close_port() {
    if (port_is_open) CloseHandle(port);
    port_is_open = 0;
}

// the port to 1200 baud and closed: the console of a Pico takes it as the sign to restart in its USB boot (BOOTSEL)
void close_port_boot() {
    put32(dcb + 4, 1200);
    SetCommState(port, dcb);
    close_port();
}

// the bytes that came (up to 256) into in_bytes, waits up to 20 ms for the first one: how many
int read_some() {
    if (ReadFile(port, in_bytes, 256, done_count, 0) == 0) return 0;
    return (int)get32(done_count);
}

void port_write(char *p, int n) {
    WriteFile(port, p, (unsigned)n, done_count, 0);
}

// what came and was not read yet is left out
void port_purge() {
    PurgeComm(port, 8);                 // PURGE_RXCLEAR
    in_pos = 0;
    in_count = 0;
}

void wait_ms(int ms) {
    Sleep((unsigned)ms);
}

void set_dtr(int on) {
    line_dtr = on;
    if (on) EscapeCommFunction(port, 5);    // SETDTR
    else EscapeCommFunction(port, 6);       // CLRDTR
}

// RTS, then DTR again as it was: usbser.sys (the USB JTAG of the ESP32-S3, -C3, -S31) sends the lines with DTR only
void set_rts(int on) {
    if (on) EscapeCommFunction(port, 3);    // SETRTS
    else EscapeCommFunction(port, 4);       // CLRRTS
    set_dtr(line_dtr);
}

// RTS alone (the classic reset over a USB serial chip: every extra request makes the step between the lines longer)
void set_rts_only(int on) {
    if (on) EscapeCommFunction(port, 3);
    else EscapeCommFunction(port, 4);
}

// DTR and RTS: on Windows one after the other (as Asmonite does it, it works there)
void set_lines(int dtr, int rts) {
    set_dtr(dtr);
    set_rts_only(rts);
}
#else
char tty[128];                  // a struct termios (60 bytes on Linux, 72 on macOS)
char lines[4];                  // the lines for TIOCMBIS

void wait_ms(int ms) {
    usleep((unsigned)ms * 1000);
}

int try_open_port() {
    int fd = open(port_name, TTY_OPEN, 0);
    if (fd < 0) return 0;
    port = (unsigned)fd;
    if (tcgetattr(fd, tty) != 0) fail("this is not a serial port");
    cfmakeraw(tty);             // bytes as they are: no echo, no line editing, 8 bits, no parity
    // no modem lines, the receiver on; not HUPCL: DTR and RTS stay on when cbrun ends (off, they may reset an ESP32)
    put32(tty + TTY_CFLAG, (get32(tty + TTY_CFLAG) | TTY_LOCAL_READ) & ~TTY_HANG_UP);
    // first another rate, then 115200: a driver sets the rate of its chip only when it changes, and after an open the
    // chip may not have the rate the port says (a CP2102 over usbip in WSL ran at half of it)
    cfsetspeed(tty, TTY_SPEED_OTHER);
    tcsetattr(fd, 0, tty);
    cfsetspeed(tty, TTY_SPEED);
    if (tcsetattr(fd, 0, tty) != 0) fail("the port does not take 115200 baud");     // TCSANOW
    // opening the port has put DTR and RTS on: they stay so. Both on is no reset and no download mode for an ESP32
    // (its EN and GPIO 0 stay high), and a Pico sends only with DTR on. Both off again would reset an ESP32 DevKit: a
    // CP2102 does not switch the two at the same moment, the ESP32 started anew and stayed in its download mode.
    // (A port without the lines, as a pseudo terminal, says no: nothing to do.)
    put32(lines, 2);
    ioctl(fd, TTY_LINES_ON, lines);
    tcflush(fd, TTY_FLUSH_IN);
    in_pos = 0;
    in_count = 0;
    port_is_open = 1;
    return 1;
}

void close_port() {
    if (port_is_open) close((int)port);
    port_is_open = 0;
}

void close_port_boot() {
    cfsetspeed(tty, TTY_SPEED_BOOT);
    tcsetattr((int)port, 0, tty);
    close_port();
}

// the bytes that came (up to 256) into in_bytes, waits up to 20 ms for the first one: how many
int read_some() {
    for (int i = 0; i < 10; i++) {
        int n = read((int)port, in_bytes, 256);
        if (n > 0) return n;
        wait_ms(2);
    }
    return 0;
}

// the port does not wait (O_NONBLOCK): what it does not take at once goes again
void port_write(char *p, int n) {
    int start = millis();
    while (n > 0 && millis() - start < 5000) {
        int k = write((int)port, p, (unsigned)n);
        if (k > 0) {
            p = p + k;
            n -= k;
        } else {
            wait_ms(1);
        }
    }
    if (n > 0) fail("the port takes no bytes");
}

void port_purge() {
    tcflush((int)port, TTY_FLUSH_IN);
    in_pos = 0;
    in_count = 0;
}

// one line on or off (TIOCMBIS, TIOCMBIC; a port without the lines says no: nothing to do)
void set_line(int bit, int on) {
    put32(lines, (unsigned)bit);
    if (on) ioctl((int)port, TTY_LINES_ON, lines);
    else ioctl((int)port, TTY_LINES_OFF, lines);
}

void set_dtr(int on) {
    line_dtr = on;
    set_line(2, on);
}

void set_rts(int on) {
    set_line(4, on);
}

void set_rts_only(int on) {
    set_line(4, on);
}

// DTR and RTS at the same moment (TIOCMSET, as esptool's UnixTightReset): one after the other both are on for a moment,
// and on the boards both on is EN high and GPIO 0 high: the ESP32 leaves its reset before GPIO 0 is low and starts from
// its flash (seen on macOS: 669 resets, never the download mode)
void set_lines(int dtr, int rts) {
    line_dtr = dtr;
    put32(lines, (unsigned)(2 * dtr + 4 * rts));
    ioctl((int)port, TTY_LINES_SET, lines);
}
#endif
#endif

void open_port() {
    if (!try_open_port()) fail("the port does not open (its name? another program has it? may this user use it?)");
}

// the packet cmd with the n bytes at data
void send_packet(int cmd, int n) {
    packet[0] = 2;
    packet[1] = cmd;
    packet[2] = n & 255;
    packet[3] = n >> 8;
    for (int i = 0; i < n; i++) packet[4 + i] = data[i];
    put32(packet + 4 + n, crc32(packet + 1, 3 + n));
    port_write(packet, n + 8);
}

// the next packet within ms milliseconds into answer: its command, or -1 (what comes before its STX is left out)
int have = 0;   // the bytes of the packet so far (from its command on); 0: no STX yet, -1: the STX came
int read_packet(int ms) {
    int start = millis();
    have = 0;
    while (millis() - start < ms) {
        int n = read_some();
        for (int i = 0; i < n; i++) {
            int b = in_bytes[i];
            if (have == 0) {
                if (b == 2) have = -1;
            } else {
                if (have < 0) have = 0;
                if (have < ANSWER_ROOM + 16) answer[have] = b;
                have++;
                if (have >= 3) {
                    int len = answer[1] | (answer[2] << 8);
                    if (len > ANSWER_ROOM) {
                        have = 0;
                    } else if (have == 3 + len + 4) {
                        if (get32(answer + 3 + len) == crc32(answer, 3 + len)) {
                            answer_length = len;
                            behind_count = 0;
                            for (int k = i + 1; k < n; k++) {
                                behind[behind_count] = in_bytes[k];
                                behind_count++;
                            }
                            return answer[0];
                        }
                        have = 0;       // a damaged packet: the next STX
                    }
                }
            }
        }
    }
    return -1;
}

// the packet cmd with n bytes of data, its answer within ms: its command ('k', 'e', 'f', ...), -1 when none came
int ask(int cmd, int n, int ms) {
    send_packet(cmd, n);
    return read_packet(ms);
}

// the packet cmd with n bytes of data, its answer: 1 for k; else 0 (an answer e: its text is said)
int request(int cmd, int n, int ms) {
    int a = ask(cmd, n, ms);
    if (a == 'k') return 1;
    if (a == 'e') {
        print("cbrun: the console says: ");
        answer[3 + answer_length] = 0;
        println(answer + 3);
    }
    return 0;
}

// ---------- the ways onto the board ----------

// the pieces into the RAM, then the start at the beginning of the code (with the arguments): the bytes
int run_in_ram() {
    int total = 0;
    for (int s = 0; s < seg_count; s++) {
        for (int off = 0; off < seg_length[s]; off += PIECE) {
            int n = seg_length[s] - off;
            if (n > PIECE) n = PIECE;
            put32(data, seg_address[s] + (unsigned)off);
            for (int i = 0; i < n; i++) data[4 + i] = program[seg_offset[s] + off + i];
            while (n % 4 != 0) {
                data[4 + n] = 0;    // whole words: the IRAM of the ESP32 takes nothing else
                n++;
            }
            if (!request('R', 4 + n, 1000)) fail("a piece did not go into the RAM");
            total += n;
        }
    }
    put32(data, seg_address[0]);
    for (int i = 0; i < run_args_length; i++) data[4 + i] = run_args[i];
    if (!request('E', 4 + run_args_length, 3000)) fail("the program did not start");
    return total;
}

// the n bytes at p as the file with the name field (20 bytes) on the board: O name length crc (its sectors are erased
// first, 50 ms each), W offset bytes, C (the console reads the file back and checks it)
void upload(char *field, char *p, int n) {
    for (int i = 0; i < NAME_FIELD; i++) data[i] = field[i];
    put32(data + NAME_FIELD, (unsigned)n);
    put32(data + NAME_FIELD + 4, crc32(p, n));
    if (!request('O', NAME_FIELD + 8, 10000 + n / 4096 * 150)) fail("the file does not open on the board");
    for (int off = 0; off < n; off += PIECE) {
        int k = n - off;
        if (k > PIECE) k = PIECE;
        put32(data, (unsigned)off);
        for (int i = 0; i < k; i++) data[4 + i] = p[off + i];
        if (!request('W', 4 + k, 3000)) fail("a piece did not go into the flash");
    }
    if (!request('C', 0, 10000 + n / 100)) fail("the file in the flash is not the one sent");
}

// the image as a file into the flash, the program after a reset, started: the bytes
int run_from_flash() {
    int n = make_image();
    upload(name_field, image, n);
    for (int i = 0; i < NAME_FIELD; i++) data[i] = name_field[i];
    if (!request('B', NAME_FIELD, 3000)) fail("the board did not take the program for its start");
    for (int i = 0; i < NAME_FIELD; i++) data[i] = name_field[i];
    if (!request('X', NAME_FIELD, 3000)) fail("the program did not start");
    return n;
}

// ---------- prepare: the console into the flash over the boot ROM of an ESP board ----------

enum {
    ROM_BLOCK = 1024,           // the bytes of a FLASH_DATA
    CHIP_ESP32 = 0,
    CHIP_C3 = 5,
    CHIP_S3 = 9,
    CHIP_S31 = 32,
    CHIP_UNKNOWN = -1
};

char board_name[24];
char consoles_dir[200];
char image_path[240];
int board_chip = 0;             // the chip of the board that was named
int rom_chip = 0;               // the chip whose registers rom_reset uses
int rom_synced = 0;             // the boot ROM answered
unsigned flash_offset = 0;      // where the boot ROM reads the image: ESP32 0x1000, ESP32-S31 0x2000, else 0
char rom_cmd[ROM_BLOCK + 32];   // a command: 0, the command, the length, the checksum, the data (from 8 on)
char rom_out[2 * ROM_BLOCK + 80];       // the same as a SLIP frame
char rom_in[ROM_BLOCK + 64];    // an answer without its SLIP: 1, the command, the length, the value, the data
int rom_in_length = 0;
unsigned rom_value = 0;
int rom_data_length = 0;        // the data of the answer without the status
int rom_error = 0;              // -1: no answer; else the error of the boot ROM
int rom_retries = 0;            // blocks the boot ROM took only the second or third time
int rom_resets = 0;
char boot_text[600];            // the first lines of the boot ROM after a reset
int boot_length = 0;
char hex_text[12];

void print_hex(unsigned v) {
    int n = 0;
    for (int shift = 28; shift >= 0; shift -= 4) {
        int d = (int)((v >> shift) & 15);
        if (d != 0 || n > 0 || shift == 0) {
            if (d < 10) hex_text[n] = '0' + d;
            else hex_text[n] = 'a' + d - 10;
            n++;
        }
    }
    hex_text[n] = 0;
    print("0x");
    print(hex_text);
}

const char *chip_name(int chip) {
    if (chip == CHIP_ESP32) return "ESP32";
    if (chip == CHIP_S3) return "ESP32-S3";
    if (chip == CHIP_C3) return "ESP32-C3";
    if (chip == CHIP_S31) return "ESP32-S31";
    return "unknown chip";
}

// where the text s begins in the n bytes at p, -1 if not there
int text_at(char *p, int n, const char *s) {
    for (int i = 0; i < n; i++) {
        int k = 0;
        while (s[k] != 0 && i + k < n && p[i + k] == s[k]) k++;
        if (s[k] == 0) return i;
    }
    return -1;
}

// the next byte from the port, -1 when none comes until ms after start
int next_byte(int start, int ms) {
    while (in_pos >= in_count) {
        if (millis() - start >= ms) return -1;
        in_count = read_some();
        in_pos = 0;
    }
    int b = in_bytes[in_pos];
    in_pos++;
    return b;
}

// the next SLIP frame within ms into rom_in: 1, or 0 when none came
int read_slip(int ms) {
    int start = millis();
    int n = -1;                 // -1: no C0 yet
    while (1) {
        int b = next_byte(start, ms);
        if (b < 0) return 0;
        if (b == 0xC0) {
            if (n > 0) {
                rom_in_length = n;
                return 1;
            }
            n = 0;              // (an end mark may be the start of the next frame)
        } else if (n >= 0) {
            if (b == 0xDB) {
                b = next_byte(start, ms);
                if (b < 0) return 0;
                if (b == 0xDC) b = 0xC0;
                else if (b == 0xDD) b = 0xDB;
            }
            if (n < ROM_BLOCK + 64) {
                rom_in[n] = b;
                n++;
            } else {
                n = -1;         // too long: not an answer
            }
        }
    }
    return 0;
}

// the word v as the i-th word of the data of the next command
void rom_word(int i, unsigned v) {
    put32(rom_cmd + 8 + 4 * i, v);
}

// the command op with n bytes of data (at rom_cmd + 8) to the boot ROM, its answer within ms: 1 when it is done (its
// value in rom_value, its data in rom_in + 8); else 0 (rom_error: -1 no answer, else the error)
int rom_command(int op, int n, unsigned checksum, int ms) {
    rom_cmd[0] = 0;
    rom_cmd[1] = op;
    rom_cmd[2] = n & 255;
    rom_cmd[3] = n >> 8;
    put32(rom_cmd + 4, checksum);
    int k = 0;
    rom_out[k] = 0xC0;
    k++;
    for (int i = 0; i < 8 + n; i++) {
        int b = rom_cmd[i];
        if (b == 0xC0) {
            rom_out[k] = 0xDB;
            rom_out[k + 1] = 0xDC;
            k += 2;
        } else if (b == 0xDB) {
            rom_out[k] = 0xDB;
            rom_out[k + 1] = 0xDD;
            k += 2;
        } else {
            rom_out[k] = b;
            k++;
        }
    }
    rom_out[k] = 0xC0;
    k++;
    port_write(rom_out, k);
    int start = millis();
    rom_error = -1;
    while (millis() - start < ms) {
        if (!read_slip(ms - (millis() - start))) return 0;
        if (rom_in_length >= 8 && rom_in[0] == 1 && rom_in[1] == op) {
            int size = rom_in[2] | (rom_in[3] << 8);
            if (size > rom_in_length - 8) size = rom_in_length - 8;
            rom_value = get32(rom_in + 4);
            if (size >= 4 && rom_in[8 + size - 4] != 0) {
                rom_error = rom_in[8 + size - 3];
                return 0;
            }
            rom_data_length = 0;
            if (size >= 4) rom_data_length = size - 4;
            rom_error = 0;
            return 1;
        }
    }
    return 0;
}

int write_reg(unsigned address, unsigned value) {
    rom_word(0, address);
    rom_word(1, value);
    rom_word(2, 0xFFFFFFFF);
    rom_word(3, 0);
    return rom_command(0x09, 16, 0, 500);
}

// a normal reset: the chip starts the program of the flash. The ESP32-S3, -C3 and -S31 over their RTC watchdog while
// the boot ROM answers (after a reset over RTS they may start in the download mode again), the ESP32 over RTS (EN)
void rom_reset() {
    if (rom_synced && rom_chip != CHIP_ESP32) {
        unsigned protect = 0x600080A8, config0 = 0x60008090, config1 = 0x60008094;
        if (rom_chip == CHIP_S3) {
            protect = 0x600080B0;
            config0 = 0x60008098;
            config1 = 0x6000809C;
        } else if (rom_chip == CHIP_S31) {
            protect = 0x20801018;
            config0 = 0x20801000;
            config1 = 0x20801004;
        }
        if (write_reg(protect, 0x50D83AA1) && write_reg(config1, 2000)) {
            // on, stage 0 resets the RTC (5) and the flash boot (bit 8), 2000 cycles of the slow clock (about 15 ms);
            // the chip may reset before it answers
            write_reg(config0, 0xD0000102);
            write_reg(protect, 0);
            rom_synced = 0;
            wait_ms(500);
            return;
        }
    }
    set_dtr(0);                 // GPIO 0 (GPIO 9) high: from the flash
    set_rts(1);
    wait_ms(200);
    set_rts(0);
    wait_ms(200);
    rom_synced = 0;
}

void rom_fail(const char *what) {
    print("cbrun: ");
    print(what);
    if (rom_error < 0) {
        println(": the boot ROM does not answer");
    } else {
        print(": the boot ROM refuses it (error ");
        print_hex((unsigned)rom_error);
        println(")");
    }
    rom_reset();
    exit(1);
}

unsigned read_reg(unsigned address) {
    rom_word(0, address);
    if (!rom_command(0x0A, 4, 0, 500)) rom_fail("a register (READ_REG)");
    return rom_value;
}

// the ESP32 at its USB serial chip (CP2102, CH340): the reset of esptool's ClassicReset, RTS low pulls EN, DTR low
// pulls GPIO 0; again and again until the boot ROM says DOWNLOAD in its first lines ("boot:0x3 (DOWNLOAD_BOOT..."),
// up to ms: 1, else 0. Few resets get there on some boards (Asmonite saw 2 to 125).
int enter_rom_classic(int ms) {
    int start = millis();
    while (millis() - start < ms) {
        rom_resets++;
        set_lines(0, 1);        // GPIO 0 high, EN low: the reset
        wait_ms(20);
        port_purge();
        set_lines(1, 0);        // GPIO 0 low when EN goes high
        wait_ms(10);
        set_dtr(0);
        boot_length = 0;
        int t = millis();
        while (millis() - t < 300) {
            int n = read_some();
            for (int i = 0; i < n; i++) {
                if (boot_length < 600) {
                    boot_text[boot_length] = in_bytes[i];
                    boot_length++;
                }
            }
            if (text_at(boot_text, boot_length, "DOWNLOAD") >= 0) {
                port_purge();
                return 1;
            }
            int p = text_at(boot_text, boot_length, "boot:0x");
            if (p >= 0 && boot_length >= p + 19) t = t - 300;   // another boot mode: the next reset
        }
    }
    return 0;
}

// the ESP32-S3, -C3, -S31 at their own USB JTAG: the reset into the boot ROM over DTR and RTS of the USB serial port
void enter_rom_usb() {
    set_rts(0);
    set_dtr(0);
    wait_ms(100);
    set_dtr(1);                 // GPIO 9 low (the strap)
    set_rts(0);
    wait_ms(100);
    set_rts(1);                 // the reset ...
    set_dtr(0);
    set_rts(1);
    wait_ms(100);
    set_dtr(0);
    set_rts(0);                 // ... ends: the boot ROM waits on the port
    rom_resets = 1;
    wait_ms(500);
    port_purge();
}

// SYNC until the boot ROM answers (tries times, 0.3 s each): 1, else 0
int rom_sync(int tries) {
    for (int t = 0; t < tries; t++) {
        rom_cmd[8] = 7;
        rom_cmd[9] = 7;
        rom_cmd[10] = 0x12;
        rom_cmd[11] = 0x20;
        for (int i = 0; i < 32; i++) rom_cmd[12 + i] = 0x55;
        if (rom_command(0x08, 36, 0, 300)) {
            wait_ms(50);        // SYNC is answered more than once: the rest is left out
            port_purge();
            return 1;
        }
    }
    return 0;
}

// the chip: GET_SECURITY_INFO (its id at byte 12), else the magic word of the ROM (the ESP32 and early ESP32-S3)
int rom_chip_id() {
    if (rom_command(0x14, 0, 0, 2000) && rom_data_length >= 16) {
        unsigned id = get32(rom_in + 8 + 12);
        if (id != 0) return (int)id;
    }
    rom_word(0, 0x40001000);
    if (!rom_command(0x0A, 4, 0, 500)) return CHIP_UNKNOWN;
    if (rom_value == 9) return CHIP_S3;
    if (rom_value == 0x00F01D83) return CHIP_ESP32;
    return CHIP_UNKNOWN;
}

// the JEDEC id of the SPI flash (command 0x9F over the registers of SPI1, as esptool flash_id): the maker in bits 7..0,
// the size as a power of two in 23..16
unsigned rom_flash_id() {
    // SPI1 of the ESP32: SPI_CMD (bit 18 starts the user command, 0 when done), SPI_USER, SPI_USER2, SPI_MISO_DLEN,
    // SPI_W0; the ESP32-S3 and -S31 have them at other places, and SPI_MEM_CTRL
    unsigned cmd = 0x3FF42000, user = 0x3FF4201C, user2 = 0x3FF42024, miso = 0x3FF4202C, w0 = 0x3FF42080, ctrl = 0;
    unsigned base = 0;
    if (rom_chip == CHIP_S3) base = 0x60002000;
    if (rom_chip == CHIP_S31) base = 0x20501000;
    if (base != 0) {
        cmd = base;
        user = base + 0x18;
        user2 = base + 0x20;
        miso = base + 0x28;
        w0 = base + 0x58;
        ctrl = base + 0x08;
    }
    unsigned old_user = read_reg(user), old_user2 = read_reg(user2), old_ctrl = 0;
    if (ctrl != 0) {
        old_ctrl = read_reg(ctrl);
        write_reg(ctrl, 0x200000);              // only WP_REG while the command goes
    }
    write_reg(miso, 23);                        // 24 bits to read
    write_reg(user, 0x90000000);                // COMMAND, MISO
    write_reg(user2, 0x7000009F);               // 8 bits of command: 0x9F
    write_reg(w0, 0);
    write_reg(cmd, 0x40000);
    int start = millis();
    while (read_reg(cmd) & 0x40000) {
        if (millis() - start > 500) rom_fail("the SPI flash (command 0x9F)");
    }
    unsigned id = read_reg(w0) & 0xFFFFFF;
    write_reg(user, old_user);
    write_reg(user2, old_user2);
    if (ctrl != 0) write_reg(ctrl, old_ctrl);
    return id;
}

// the n bytes of image into the flash at flash_offset: FLASH_BEGIN (it erases first: up to 30 s a MB), then blocks of
// 1024 bytes (the last one filled with FF), each with the checksum 0xEF xor its bytes; a block goes again (up to three
// times) when the boot ROM refuses it or does not answer, as esptool does (Asmonite saw a wrong checksum now and then)
void rom_write_flash(int n) {
    int blocks = (n + ROM_BLOCK - 1) / ROM_BLOCK;
    rom_word(0, (unsigned)n);
    rom_word(1, (unsigned)blocks);
    rom_word(2, ROM_BLOCK);
    rom_word(3, flash_offset);
    rom_word(4, 0);                             // not encrypted (the boot ROM of the ESP32 takes four words only)
    int words = 5;
    if (rom_chip == CHIP_ESP32) words = 4;
    if (!rom_command(0x02, 4 * words, 0, 10000 + n / 1024 * 30)) rom_fail("the flash (FLASH_BEGIN)");
    for (int seq = 0; seq < blocks; seq++) {
        int sum = 0xEF;
        for (int i = 0; i < ROM_BLOCK; i++) {
            int b = 0xFF;
            if (seq * ROM_BLOCK + i < n) b = image[seq * ROM_BLOCK + i];
            rom_cmd[24 + i] = b;
            sum = sum ^ b;
        }
        int done = 0;
        for (int attempt = 0; attempt < 3 && !done; attempt++) {
            rom_word(0, ROM_BLOCK);
            rom_word(1, (unsigned)seq);
            rom_word(2, 0);
            rom_word(3, 0);
            if (rom_command(0x03, 16 + ROM_BLOCK, (unsigned)sum, 5000)) {
                done = 1;
            } else if (attempt < 2) {
                rom_retries++;
                wait_ms(50);
                port_purge();
            }
        }
        if (!done) rom_fail("a block of the flash (FLASH_DATA)");
        print(".");
    }
    println("");
}

// ---------- prepare: then over the console ----------

char help_path[240];
char help_text[8192];
int help_length = -1;           // -1: no help file
char help_field[NAME_FIELD];
int force = 0;                  // --force: the console written also when it is the same

// help.txt of the console: <folder>/<board>.help (tools/console_images.py of Asmonite takes it from
// boards/<board>/help.txt; the ESP32-S3 has the one of the ESP32). Without it no help.txt (help in the console then
// shows a short list).
void load_help() {
    append(help_path, consoles_dir);
    append(help_path, "/");
    append(help_path, board_name);
    append(help_path, ".help");
    int n = file_size(help_path);
    if (n < 0) {
        print("cbrun: no help file (");
        print(help_path);
        println("): the board gets no help.txt");
        return;
    }
    if (n > 8192) fail("the help file is too large");
    file_read(help_path, help_text, 0, n);
    help_length = n;
    for (int i = 0; i < NAME_FIELD; i++) help_field[i] = 0;
    append(help_field, "help.txt");
}

// the console answers P within ms: 1, else 0
int console_answers(int ms) {
    int start = millis();
    int sent = 0;
    while (millis() - start < ms) {
        sent++;
        if (ask('P', 0, 300) == 'k') {
            // a console that answered late (it had just started, as after prepare): the answers to the P before come
            // after this one; read here, else the next packet takes one of them for its answer
            if (sent > 1) {
                while (read_packet(400) >= 0) wait_ms(1);
            }
            return 1;
        }
        wait_ms(50);
    }
    return 0;
}

// the board a console names (packet H): "pico", "pico2", "esp32c3", "esp32s31"; "" when it does not say (the consoles of
// the ESP32 and of the ESP32-S3 have no H, older consoles neither). Its text in board_said.
char board_said[64];

int starts_with(const char *s, const char *start) {
    int i = 0;
    while (start[i] != 0) {
        if (s[i] != start[i]) return 0;
        i++;
    }
    return 1;
}

char *board_answer() {
    board_said[0] = 0;
    if (ask('H', 0, 1000) != 'k') return "";
    int n = answer_length;
    if (n > 63) n = 63;
    for (int i = 0; i < n; i++) board_said[i] = answer[3 + i];
    board_said[n] = 0;
    if (starts_with(board_said, "Raspberry Pi Pico 2")) return "pico2";
    if (starts_with(board_said, "Raspberry Pi Pico")) return "pico";
    if (starts_with(board_said, "ESP32-C3")) return "esp32c3";
    if (starts_with(board_said, "ESP32-S31")) return "esp32s31";
    return "";
}

// the board that was named (prepare, --board) is the one at the port, as far as its console says; else cbrun ends: a
// program or a console of another board would not run there
void check_board() {
    if (board_name[0] == 0) return;
    char *b = board_answer();
    if (b[0] == 0 || same_text(b, board_name)) return;
    print("cbrun: the board at this port is a ");
    print(board_said);
    print(", not a ");
    if (same_text(board_name, "pico")) println("Raspberry Pi Pico");
    else if (same_text(board_name, "pico2")) println("Raspberry Pi Pico 2");
    else if (same_text(board_name, "esp32c3")) println("ESP32-C3");
    else if (same_text(board_name, "esp32s31")) println("ESP32-S31");
    else if (same_text(board_name, "esp32s3")) println("ESP32-S3");
    else if (same_text(board_name, "esp32")) println("ESP32");
    else println(board_name);
    println("       (programs and consoles differ from board to board: translate the program for that board)");
    exit(1);
}

// after the reset into the program: the port anew (a board at its own USB leaves the USB for a moment; under WSL some
// seconds), then the console, within ms: 1, else 0
int reconnect(int ms) {
    close_port();
    int start = millis();
    while (millis() - start < ms) {
        wait_ms(300);
        print(".");
        if (try_open_port()) {
            if (console_answers(1000)) return 1;
            close_port();
        }
    }
    return 0;
}

// the file name is on the board with these n bytes (its length and CRC-32 in the list, packet L): 1, else 0 (also when
// the list does not fit into one answer)
int on_board(const char *name, char *p, int n) {
    if (ask('L', 0, 3000) != 'l') return 0;
    unsigned crc = crc32(p, n);
    for (int i = 0; i + 28 <= answer_length; i += 28) {
        if (same_text(answer + 3 + i, name) && get32(answer + 3 + i + 20) == (unsigned)n
            && get32(answer + 3 + i + 24) == crc) return 1;
    }
    return 0;
}

// help.txt for a Pico without a WiFi chip: without the lines of wlan, name and passwd (its console does not know them
// there), as Asmonite does it (BoardFiles.HelpWithoutWifi)
void help_without_wifi() {
    int from = 0, to = 0;
    while (from < help_length) {
        int end = from;
        while (end < help_length && help_text[end] != '\n') end++;
        if (end < help_length) end++;              // the line with its line break
        int k = from;
        while (k < end && (help_text[k] == ' ' || help_text[k] == '\t')) k++;
        int drop = text_at(help_text + k, end - k, "wlan ") == 0 || text_at(help_text + k, end - k, "name ") == 0
            || text_at(help_text + k, end - k, "passwd ") == 0;
        if (!drop) {
            for (int i = from; i < end; i++) {
                help_text[to] = help_text[i];
                to++;
            }
        }
        from = end;
    }
    help_length = to;
}

// the files of the WiFi chip of a Pico W or Pico 2 W (Infineon CYW43439: its firmware, its CLM data, the NVRAM of the
// board) from <folder>/infineon onto the board, each one that is not there with its bytes: "wlan on" in the console
// starts the chip with them
char wifi_path[300];
char wifi_field[NAME_FIELD];

void put_wifi_file(const char *name) {
    wifi_path[0] = 0;
    append(wifi_path, consoles_dir);
    append(wifi_path, "/infineon/");
    append(wifi_path, name);
    int n = file_size(wifi_path);
    if (n < 0) {
        print("cbrun: the file for the WiFi chip is not there: ");
        println(wifi_path);
        exit(1);
    }
    if (n > FILE_ROOM) fail("a file for the WiFi chip is too large");
    file_read(wifi_path, program, 0, n);
    if (on_board(name, program, n)) return;
    for (int i = 0; i < NAME_FIELD; i++) wifi_field[i] = 0;
    append(wifi_field, name);
    print("cbrun: ");
    print(name);
    println(" onto the board (for its WiFi chip)");
    upload(wifi_field, program, n);
}

// the file system of the board: a new one when there is none (packet M), help.txt onto it when it is not there with
// the same bytes (a Pico W: the files of its WiFi chip too); at the end what the console has (packet F: files, bytes
// in use, bytes free)
void board_files() {
    int a = ask('F', 0, 3000);
    if (a == 'e') {
        answer[3 + answer_length] = 0;
        if (text_at(answer + 3, answer_length, "file system") < 0) {
            print("cbrun: the console says: ");
            println(answer + 3);
            exit(1);
        }
        println("cbrun: no file system in the flash yet: a new, empty one");
        if (!request('M', 0, 30000)) fail("the board made no file system");
        a = ask('F', 0, 3000);
    }
    if (a != 'f' || answer_length < 12) fail("the console does not tell its file system (packet F)");
    // a Pico: its console names the board (packet H: "Raspberry Pi Pico W", ...); one with a WiFi chip gets its files,
    // one without help.txt without the lines of WiFi
    int w_board = 0;
    if (pico && ask('H', 0, 1500) == 'k' && answer_length > 2) {
        answer[3 + answer_length] = 0;
        print("cbrun: the board: ");
        println(answer + 3);
        if (answer[3 + answer_length - 2] == ' ' && answer[3 + answer_length - 1] == 'W') w_board = 1;
        else if (text_at(answer + 3, answer_length, "WiFi: ESP8285") < 0 && help_length >= 0) help_without_wifi();
    }
    if (help_length >= 0) {
        if (on_board("help.txt", help_text, help_length)) {
            println("cbrun: help.txt is on the board already");
        } else {
            upload(help_field, help_text, help_length);
            println("cbrun: help.txt onto the board");
        }
    }
    if (w_board) {
        put_wifi_file("43439A0.bin");
        put_wifi_file("43439A0_clm.bin");
        put_wifi_file("nvram_rp2040.bin");
    }
    a = ask('F', 0, 3000);
    if (a != 'f' || answer_length < 12) fail("the console does not tell its file system (packet F)");
    print("cbrun: ready: the console runs, ");
    print_int((int)get32(answer + 3));
    print(" file(s), ");
    print_int((int)(get32(answer + 11) / 1024));
    println(" KB free");
}

// the console into the flash over the boot ROM: download mode, the chip checked, the n bytes of image at
// flash_offset, a reset into the program
void flash_console(int n) {
    print("cbrun: the ");
    print(chip_name(board_chip));
    println(" into the download mode of its boot ROM");
    if (board_chip == CHIP_ESP32) {
        if (!enter_rom_classic(10000)) {
            println("cbrun: the board does not go into the download mode by itself: hold its button BOOT (next to EN)");
            if (!enter_rom_classic(30000)) {
                // what the board said after the last reset (its boot ROM: "rst:... boot:0x13 ..."), the readable part
                print("cbrun: ");
                print_int(rom_resets);
                print(" resets; after the last one the board sent ");
                print_int(boot_length);
                print(" bytes");
                if (boot_length > 0) print(": ");
                int shown = 0;
                for (int i = 0; i < boot_length && shown < 160; i++) {
                    int c = boot_text[i];
                    if (c >= 32 && c < 127) {
                        data[0] = c;
                        data[1] = 0;
                        print(data);
                        shown++;
                    } else if (c == 10) {
                        print(" | ");
                    }
                }
                println("");
                fail("the ESP32 did not go into the download mode of its boot ROM (hold BOOT, then again)");
            }
        }
    } else {
        enter_rom_usb();
    }
    if (!rom_sync(10)) fail("the boot ROM does not answer on this port (the board? the port?)");
    rom_synced = 1;
    int chip = rom_chip_id();
    if (chip != board_chip) {
        print("cbrun: the chip on this port is no ");
        print(chip_name(board_chip));
        print(" but ");
        if (chip == CHIP_UNKNOWN) {
            println("an unknown one");
        } else {
            print(chip_name(chip));
            print(" (chip id ");
            print_int(chip);
            println(")");
        }
        if (chip != CHIP_UNKNOWN) rom_chip = chip;
        rom_reset();
        exit(1);
    }
    rom_word(0, 0);
    rom_word(1, 0);
    if (!rom_command(0x0D, 8, 0, 2000)) rom_fail("the flash (SPI_ATTACH)");
    if (board_chip != CHIP_C3) {
        unsigned id = rom_flash_id();
        int power = (int)((id >> 16) & 255);
        if (power >= 0x10 && power <= 0x1A) {
            unsigned size = (unsigned)1 << power;
            print("cbrun: the flash has ");
            print_int((int)(size >> 20));
            println(" MB");
            if (flash_offset + (unsigned)n > size) fail("the console does not fit into the flash");
        }
    }
    print("cbrun: ");
    print_int(n);
    print(" bytes into the flash at ");
    print_hex(flash_offset);
    println("");
    rom_write_flash(n);
    if (rom_retries > 0) {
        print("cbrun: ");
        print_int(rom_retries);
        println(" block(s) went twice: the boot ROM refused them the first time");
    }
    rom_reset();
    print("cbrun: the console is on the board (");
    print_int(rom_resets);
    println(" reset(s) into the boot ROM)");
}

// ---------- prepare: a Pico or Pico 2 over its USB boot ----------

char drive[300];                // the drive of the USB boot, with its / or \ at the end; "" none
char info_path[320];
char info_text[512];
char uf2_path[320];
const char *board_id;           // what INFO_UF2.TXT of the drive says: Board-ID: RPI-RP2 or Board-ID: RP2350
const char *drive_label;        // its name on Linux and macOS: RPI-RP2, RP2350
unsigned console_length = 0;    // the console in the flash (consoles.txt): its length and CRC-32 (packet K)
unsigned console_crc = 0;

// the drive (drive) is the one of the USB boot of this chip: its INFO_UF2.TXT names the board
int is_boot_drive() {
    info_path[0] = 0;
    append(info_path, drive);
    append(info_path, "INFO_UF2.TXT");
    int n = file_size(info_path);
    if (n <= 0) return 0;
    if (n > 511) n = 511;
    if (file_read(info_path, info_text, 0, n) < 0) return 0;
    return text_at(info_text, n, board_id) >= 0;
}

#ifdef _WIN32
// the drives D: .. Z: that are removable (no "there is no disk" window: SetErrorMode)
int find_drive() {
    SetErrorMode(1);                    // SEM_FAILCRITICALERRORS
    unsigned mask = GetLogicalDrives();
    for (int d = 3; d < 26; d++) {
        if ((mask >> d) & 1) {
            drive[0] = 'A' + d;
            drive[1] = ':';
            drive[2] = '\\';
            drive[3] = 0;
            if (GetDriveTypeA(drive) == 2 && is_boot_drive()) return 1;     // DRIVE_REMOVABLE
        }
    }
    drive[0] = 0;
    return 0;
}
#endif

#ifdef __wasm__
// in the browser the drive the user chose is the folder drive/ of the files the page gives cbrun
int find_drive() {
    drive[0] = 0;
    append(drive, "drive/");
    if (is_boot_drive()) return 1;
    drive[0] = 0;
    return 0;
}
#endif

#ifdef __APPLE__
// /Volumes/RPI-RP2, /Volumes/RP2350
int find_drive() {
    drive[0] = 0;
    append(drive, "/Volumes/");
    append(drive, drive_label);
    append(drive, "/");
    if (is_boot_drive()) return 1;
    drive[0] = 0;
    return 0;
}

int *__error();

// macOS keeps a removable drive from programs it was not allowed to (EPERM): started over ssh it never asks, in the
// Terminal it asks once on the screen
void drive_hint() {
    info_path[0] = 0;
    append(info_path, "/Volumes/");
    append(info_path, drive_label);
    append(info_path, "/INFO_UF2.TXT");
    int fd = open(info_path, 0, 0);
    if (fd >= 0) {
        close(fd);
        return;
    }
    if (*__error() == 1) {
        print("cbrun: macOS does not let cbrun read /Volumes/");
        println(drive_label);
        fail("allow it the access to removable volumes (System Settings > Privacy & Security; over ssh it never asks)");
    }
}
#else
void drive_hint() {
}
#endif

#ifdef __linux__
// where the desktops mount it: /media/<user>/RPI-RP2 (Ubuntu, Debian), /run/media/<user>/RPI-RP2 (Fedora, Arch),
// else /media/RPI-RP2 or /mnt/RPI-RP2 (mounted by hand)
int try_drive(const char *a, const char *b) {
    drive[0] = 0;
    append(drive, a);
    append(drive, b);
    append(drive, drive_label);
    append(drive, "/");
    return is_boot_drive();
}

char user_dir[200];             // <user>/ ("" unknown)
char env_text[16384];

// $USER from /proc/self/environ (not getenv: it gives an address of 64 bits, cbelle keeps 32 bits of a pointer)
void read_user() {
    user_dir[0] = 0;
    int fd = open("/proc/self/environ", 0, 0);
    if (fd < 0) return;
    int n = 0;
    while (n < 16383) {
        int k = read(fd, env_text + n, (unsigned)(16383 - n));
        if (k <= 0) break;
        n += k;
    }
    close(fd);
    env_text[n] = 0;
    for (int i = 0; i < n; i++) {
        if ((i == 0 || env_text[i - 1] == 0) && text_at(env_text + i, 5, "USER=") == 0 && env_text[i + 5] != 0) {
            int k = 0;
            while (env_text[i + 5 + k] != 0 && k < 190) {
                user_dir[k] = env_text[i + 5 + k];
                k++;
            }
            user_dir[k] = '/';
            user_dir[k + 1] = 0;
            return;
        }
    }
}

int find_drive() {
    read_user();
    if (user_dir[0] != 0) {
        if (try_drive("/media/", user_dir) || try_drive("/run/media/", user_dir)) return 1;
    }
    if (try_drive("/media/", "") || try_drive("/mnt/", "")) return 1;
    drive[0] = 0;
    return 0;
}
#endif

// the drive of the USB boot within ms: 1, else 0
int wait_drive(int ms) {
    int start = millis();
    while (millis() - start < ms) {
        if (find_drive()) return 1;
        wait_ms(200);
    }
    return 0;
}

// the line of the board in consoles.txt ("pico      31668 bytes at 0x00000  crc 0x1ca8b872  pico.uf2"): the length
// of its console and its CRC
void read_console_line() {
    info_path[0] = 0;
    append(info_path, consoles_dir);
    append(info_path, "/consoles.txt");
    int size = file_size(info_path);
    if (size < 0 || size > MAP_ROOM - 1) fail("consoles.txt is not in the folder of the consoles");
    file_read(info_path, map_text, 0, size);
    map_text[size] = 0;
    pos = 0;
    while (pos < size) {
        int k = 0;
        while (board_name[k] != 0 && map_text[pos + k] == board_name[k]) k++;
        if (board_name[k] == 0 && map_text[pos + k] == ' ') {
            pos += k;
            console_length = (unsigned)read_decimal();
            int c = text_at(map_text + pos, size - pos, "crc ");
            if (c < 0) break;
            pos += c + 4;
            console_crc = read_hex();
            return;
        }
        while (pos < size && map_text[pos] != '\n') pos++;
        pos++;
    }
    fail("consoles.txt has no line for this board");
}

// cbrun prepare <port> pico|pico2: the console as a UF2 file onto the drive of the USB boot (BOOTSEL), as Asmonite
// does it without the debug probe. A Pico with the console gets there by 1200 baud at its port; one without it is
// plugged in with BOOTSEL held. Then the console at the port, and the file system as for the ESP boards.
void prepare_pico(int rp2350) {
    pico = 1;
    unsigned family = 0xE48BFF56;       // RP2040
    board_id = "Board-ID: RPI-RP2";
    drive_label = "RPI-RP2";
    if (rp2350) {
        family = 0xE48BFF59;            // RP2350 Arm secure
        board_id = "Board-ID: RP2350";
        drive_label = "RP2350";
    }
    append(image_path, consoles_dir);
    append(image_path, "/");
    append(image_path, board_name);
    append(image_path, ".uf2");
    int n = file_size(image_path);
    if (n < 0) {
        print("cbrun: the console is not there: ");
        println(image_path);
        exit(1);
    }
    if (n < 512 || n % 512 != 0 || n > FILE_ROOM) fail("the UF2 file of the console has a wrong length");
    file_read(image_path, image, 0, n);
    if (get32(image) != 0x0A324655 || get32(image + 28) != family) {
        print("cbrun: ");
        print(image_path);
        println(" is not the console of this Pico");
        exit(1);
    }
    read_console_line();
    load_help();
    make_crc_table();
    if (find_drive()) {
        print("cbrun: the Pico waits in its USB boot (");
        print(drive);
        println(")");
    } else {
        drive_hint();
        if (no_port) fail("the drive of the USB boot is not there: hold BOOTSEL while you plug the Pico in");
        if (!try_open_port())
            fail("the port does not open. A Pico without the console: hold BOOTSEL while you plug it in, then again");
        data[0] = 3;
        port_write(data, 1);
        wait_ms(300);
        port_purge();
        if (!console_answers(1500))
            fail("no console answers on this port. A Pico without it: hold BOOTSEL while you plug it in, then again");
        check_board();
        put32(data, 0);
        put32(data + 4, console_length);
        if (!force && ask('K', 8, 3000) == 'k' && answer_length == 4 && get32(answer + 3) == console_crc) {
            println("cbrun: the console on the board is this one already: not written again (--force writes it)");
            board_files();
            return;
        }
        println("cbrun: the Pico into its USB boot (1200 baud)");
        close_port_boot();
        int drive_ms = 10000;
#ifdef __wasm__
        // in the browser the user chooses the drive (a button of the page): time for that
        println("cbrun: choose its drive on the page (RPI-RP2 or RP2350)");
        drive_ms = 120000;
#endif
        if (!wait_drive(drive_ms)) {
            drive_hint();
            fail("the drive of the USB boot did not come (else: hold BOOTSEL while you plug the Pico in)");
        }
        print("cbrun: its drive: ");
        println(drive);
    }
    uf2_path[0] = 0;
    append(uf2_path, drive);
    append(uf2_path, "asmonite.uf2");
    print("cbrun: ");
    print_int(n);
    println(" bytes of UF2 onto the drive (the boot ROM writes the console into the flash)");
    // the boot ROM may start the console before the file is closed: the drive is gone then
    if (file_write(uf2_path, image, n) < 0 && is_boot_drive()) fail("the drive takes no file");
    int start = millis();
    while (is_boot_drive() && millis() - start < 10000) wait_ms(250);
    if (is_boot_drive()) fail("the drive took the UF2 file, but the Pico did not start it");
    if (no_port) {
        // the port of the console is a new one of the system: cbrun prepare at it does the rest
        println("cbrun: the console runs; its files: cbrun prepare <its port> again");
        return;
    }
    print("cbrun: waiting for the console");
    if (!reconnect(20000)) {
        println("");
        fail("the console does not answer at this port (which port did the system give it?)");
    }
    println("");
    board_files();
}

// cbrun prepare <port> <board> [folder]: the console of the board into its flash
void prepare() {
    if (same_text(board_name, "esp32")) {
        board_chip = CHIP_ESP32;
        flash_offset = 0x1000;
    } else if (same_text(board_name, "esp32s3")) {
        board_chip = CHIP_S3;
    } else if (same_text(board_name, "esp32c3")) {
        board_chip = CHIP_C3;
    } else if (same_text(board_name, "esp32s31")) {
        board_chip = CHIP_S31;
        flash_offset = 0x2000;
    } else if (same_text(board_name, "pico")) {
        prepare_pico(0);
        return;
    } else if (same_text(board_name, "pico2")) {
        prepare_pico(1);
        return;
    } else {
        fail("unknown board: esp32, esp32s3, esp32c3, esp32s31, pico, pico2");
    }
    rom_chip = board_chip;
    append(image_path, consoles_dir);
    append(image_path, "/");
    append(image_path, board_name);
    append(image_path, ".img");
    int n = file_size(image_path);
    if (n < 0) {
        print("cbrun: the console is not there: ");
        println(image_path);
        exit(1);
    }
    if (n < 32 || n > FILE_ROOM) fail("the file of the console has a wrong length");
    file_read(image_path, image, 0, n);
    if (image[0] != 0xE9 || image[12] != board_chip) {
        print("cbrun: ");
        print(image_path);
        print(" is not the console of the ");
        println(chip_name(board_chip));
        exit(1);
    }
    load_help();
    open_port();
    make_crc_table();
    // a console on the board already (a program that runs ends by Ctrl+C): is it this one? Packet K gives the CRC-32
    // of the room of the console in the flash
    int current = 0;
    data[0] = 3;
    port_write(data, 1);
    wait_ms(300);
    port_purge();
    if (console_answers(1500)) {
        check_board();
        put32(data, flash_offset);
        put32(data + 4, (unsigned)n);
        if (ask('K', 8, 3000) == 'k' && answer_length == 4 && get32(answer + 3) == crc32(image, n)) current = 1;
    }
    if (current && !force) {
        println("cbrun: the console on the board is this one already: not written again (--force writes it)");
    } else {
        flash_console(n);
        print("cbrun: waiting for the console");
        if (!reconnect(15000)) {
            println("");
            fail("the console does not answer after the reset");
        }
        println("");
    }
    board_files();
}

// ---------- the program ----------

// ---------- debug: a bridge between a debugger (the extension for VS Code) and the console ----------

// The bytes of stdin go to the port, the bytes of the port to stdout, as they are: the debugger speaks the packets of
// the console and of its debug monitor itself. When stdin ends (the debugger is gone), a program that still runs
// under the monitor stops (Ctrl+C) and ends (packet k): the console is at its prompt again.
char bridge_in[1024];
#ifdef __wasm__
void bridge() {
    fail("cbrun debug is not there in the browser");
}
#else
#ifdef _WIN32
int PeekNamedPipe(unsigned h, char *buf, unsigned size, char *got, char *avail, char *left);
char pipe_avail[4];
char pipe_got[4];

void bridge() {
    unsigned in = GetStdHandle(-10);
    unsigned out = GetStdHandle(-11);
    timeouts[2] = 2;            // a read waits up to 2 ms for its first byte: then stdin is looked at
    SetCommTimeouts(port, timeouts);
    while (1) {
        if (ReadFile(port, in_bytes, 256, done_count, 0) == 0) return;      // the board is gone
        int n = (int)get32(done_count);
        if (n > 0) WriteFile(out, in_bytes, (unsigned)n, done_count, 0);
        if (PeekNamedPipe(in, 0, 0, 0, pipe_avail, 0) == 0) return;          // stdin has ended
        int a = (int)get32(pipe_avail);
        if (a > 0) {
            if (a > 1024) a = 1024;
            if (ReadFile(in, bridge_in, (unsigned)a, pipe_got, 0) == 0) return;
            port_write(bridge_in, (int)get32(pipe_got));
        }
    }
}
#else
int poll(char *fds, unsigned n, int ms);
char poll_fds[16];              // two struct pollfd: the fd, the events (POLLIN 1), what came (at 6 and 14)

void bridge() {
    while (1) {
        put32(poll_fds, 0);
        put32(poll_fds + 4, 1);
        put32(poll_fds + 8, port);
        put32(poll_fds + 12, 1);
        poll(poll_fds, 2, 1000);
        if (poll_fds[14] & 0x38) return;                // POLLERR, POLLHUP, POLLNVAL: the board is gone
        if (poll_fds[14] & 1) {
            int n = read((int)port, in_bytes, 256);
            if (n > 0) write(1, in_bytes, (unsigned)n);
        }
        if (poll_fds[6] & 0x39) {
            int a = read(0, bridge_in, 1024);
            if (a <= 0) return;                         // stdin has ended
            port_write(bridge_in, a);
        }
    }
}
#endif
#endif

void debug_bridge() {
    open_port();
    bridge();
    data[0] = 3;
    port_write(data, 1);
    wait_ms(300);
    send_packet('k', 0);
    // what the console answers is read here (the next one to open the port would get it)
    int start = millis();
    while (millis() - start < 500) read_some();
    close_port();
}

void usage() {
    println("cbrun: a program of cbelle onto the board (ESP32, ESP32-S3, ESP32-C3, ESP32-S31, Pico, Pico 2), started");
    println("  cbrun <port> <program> [args]     into the RAM: cbrun COM14 blink (blink.map next to it),");
    println("                                    cbrun /dev/ttyUSB0 blink, cbrun /dev/cu.usbmodem1101 blink");
    println("  cbrun <port> <program> --boot     into the flash: the program after every reset");
    println("  cbrun --board <board> <port> ...  the same, when the board at the port is this one (its console says)");
    println("  cbrun prepare <port> <board> [folder] [--force]   once per board: the console onto it (esp32,");
    println("                                    esp32s3, esp32c3, esp32s31, pico, pico2) from <folder> (else");
    println("                                    consoles or cbrun/consoles); the same console stays unless --force");
    println("                                    (port - : a Pico in its USB boot, only the console)");
    println("  cbrun debug <port> <board>        a bridge for a debugger: stdin to the port, the port to stdout");
    exit(2);
}

// the name of the port for the system: \\.\COM14 on Windows (the name it takes also from COM10 on), else as it is
void make_port_name() {
#ifdef _WIN32
    port_name[0] = '\\';
    port_name[1] = '\\';
    port_name[2] = '.';
    port_name[3] = '\\';
#else
    int k = 0;
    while (port_name[k + 4] != 0) {
        port_name[k] = port_name[k + 4];
        k++;
    }
    port_name[k] = 0;
#endif
}

int main() {
    char *rest = next_word(args(), port_name + 4, 64);
    // --board pico2: the program is for this board (its console says which it is: packet H)
    if (same_text(port_name + 4, "--board")) {
        rest = next_word(rest, board_name, 24);
        rest = next_word(rest, port_name + 4, 64);
    }
    if (same_text(port_name + 4, "debug")) {
        rest = next_word(rest, port_name + 4, 64);
        rest = next_word(rest, board_name, 24);
        if (port_name[4] == 0 || board_name[0] == 0) usage();
        pico = board_name[0] == 'p';
        make_crc_table();
        make_port_name();
        debug_bridge();
        return 0;
    }
    if (same_text(port_name + 4, "prepare")) {
        rest = next_word(rest, port_name + 4, 64);
        rest = next_word(rest, board_name, 24);
        if (port_name[4] == 0 || board_name[0] == 0) usage();
        no_port = same_text(port_name + 4, "-");
        if (no_port && !same_text(board_name, "pico") && !same_text(board_name, "pico2"))
            fail("the port - (none yet) is for a Pico in its USB boot only");
        while (rest[0] != 0) {
            rest = next_word(rest, file_name, 200);
            if (same_text(file_name, "--force")) {
                force = 1;
            } else if (file_name[0] != 0) {
                consoles_dir[0] = 0;
                append(consoles_dir, file_name);
            }
        }
        // without a folder: consoles here (in cbrun/), else cbrun/consoles (at the top of the repository)
        if (consoles_dir[0] == 0) {
            append(consoles_dir, "consoles");
            if (file_size("consoles/consoles.txt") < 0 && file_size("cbrun/consoles/consoles.txt") >= 0) {
                consoles_dir[0] = 0;
                append(consoles_dir, "cbrun/consoles");
            }
        }
        make_port_name();
        prepare();
        return 0;
    }
    rest = next_word(rest, file_name, 200);
    if (port_name[4] == 0 || file_name[0] == 0) usage();
    while (rest[0] == ' ') rest = rest + 1;
    next_word(rest, run_args, 16);
    if (same_text(run_args, "--boot")) boot = 1;
    else {
        while (rest[run_args_length] != 0 && run_args_length < 255) {
            run_args[run_args_length] = rest[run_args_length];
            run_args_length++;
        }
    }
    make_port_name();
    append(map_name, file_name);
    append(map_name, ".map");
    make_name_field();
    int size = file_size(file_name);
    if (size < 0) fail("the program is not there");
    if (size > FILE_ROOM) fail("the program is too large");
    file_read(file_name, program, 0, size);
    int map_size = file_size(map_name);
    if (map_size < 0) fail("its map is not there (cbelle ... --map <program>.map)");
    if (map_size > MAP_ROOM - 1) fail("its map is too large");
    file_read(map_name, map_text, 0, map_size);
    read_map(map_size);
    for (int s = 0; s < seg_count; s++) {
        if (seg_offset[s] + seg_length[s] > size) fail("the map does not fit the program (translated anew?)");
    }
    pico = (seg_address[0] >> 24) == 0x20;
    make_crc_table();
    open_port();

    // the console: it answers P (opening the port may start the board again: then it needs a moment). A program
    // that runs still (one cbrun started before) ends by Ctrl+C first.
    data[0] = 3;
    port_write(data, 1);
    wait_ms(300);
    port_purge();
    int start = millis(), there = 0;
    while (!there && millis() - start < 4000) {
        there = request('P', 0, 500);
        if (!there) wait_ms(100);
    }
    if (!there) fail("no console of Asmonite answers on this port (Prepare Board in Asmonite, once)");
    check_board();

    int bytes = 0;
    if (boot) bytes = run_from_flash();
    else bytes = run_in_ram();
    print("cbrun: ");
    print_int(bytes);
    if (boot) print(" bytes into the flash, the program after every reset; it runs");
    else print(" bytes into the RAM; the program runs");
    println(" (Ctrl+C ends cbrun, the program goes on)");

    // what the board writes (its first bytes may have come with the answer to E or X)
    if (behind_count > 0) con_write(behind, behind_count);
    while (1) {
        int n = read_some();
        if (n > 0) con_write(in_bytes, n);
    }
    return 0;
}
