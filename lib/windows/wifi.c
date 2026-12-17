// The "WiFi" of a PC for C programs, for include "wifi.c" (after console.c): the functions of lib\<board>\wifi.c, so
// net.c and the network examples of examples\common run on Windows too. A PC is in its network already: there is no
// station to connect, wifi_connect_saved only finds the connection of the PC (the adapter of its route to the
// internet: its MAC, address, mask, router, and the DNS server of Windows).
//
// net.c sends and receives Ethernet frames (wifi_send, wifi_recv). Windows lets a program without administrator rights
// send no such frames, so this file takes them apart and does what they ask with the functions of Windows:
//   ARP request          the ARP table of Windows (GetIpNetTable; a UDP packet makes Windows ask): the
//                        answer comes back as an ARP reply frame, without waiting (see wl_arp)
//   ICMP echo request    IcmpSendEcho (iphlpapi.dll): the echo reply comes back as a frame (its time to live)
//   UDP packet           a UDP socket (ws2_32.dll) bound to its source port: sendto; what comes to the sockets
//                        comes back as UDP frames (wifi_recv). wifi_udp_listen opens a port for packets of others
//                        (udp_listen of net.c, udpecho.c). When Windows has the port already (123: the time service),
//                        the socket takes another one, and the frames still name the port of the program.
//   mDNS (port 5353)     not sent: Windows itself answers there, for the name of the PC (wifi_board_name)
// TCP does not go through frames on Windows: lib\windows\tcp.c uses the TCP of Windows. wifi_scan asks the WiFi
// adapter of the PC (wlanapi.dll), wifi_pings the count of Windows (it answers pings itself).
//
// The names of the parameters and local variables here begin with wl_: in cBelle a local may not have the name of a
// global of the program that includes this file.
//
// The same file for Windows x86, x64 and ARM64 (cbelle --target windows-x64, windows-arm64): on x64 and ARM64 the
// pointers and handles in the structures of Windows have 8 bytes, so the fields behind them lie further on (wl_w64
// tells which one the program is for; the pointers Windows gives are below 2 GB, their low 4 bytes are the address).

// a C++ compiler takes these by their names of C
#ifdef __cplusplus
extern "C" {
#endif
#pragma import ws2_32.dll
int WSAStartup(int ver, char *data);
unsigned socket(int af, int type, int proto);
int bind(unsigned s, char *addr, int len);
int sendto(unsigned s, char *buf, int n, int flags, char *to, int tolen);
int recvfrom(unsigned s, char *buf, int n, int flags, char *from, char *fromlen);
int select(int nfds, char *rd, char *wr, char *ex, char *tv);
int setsockopt(unsigned s, int level, int name, char *val, int len);
int closesocket(unsigned s);

#pragma import iphlpapi.dll
unsigned GetBestInterface(unsigned dest, char *index);
unsigned GetAdaptersInfo(char *buf, char *len);
unsigned GetNetworkParams(char *buf, char *len);
unsigned GetIpNetTable(char *table, char *size, int order);
unsigned GetIcmpStatistics(char *mib);
unsigned IcmpCreateFile();
unsigned IcmpSendEcho(unsigned h, unsigned dest, char *data, int size, unsigned options, char *reply, int rsize,
                      int timeout);

#pragma import wlanapi.dll
unsigned WlanOpenHandle(unsigned ver, unsigned res, char *negotiated, char *handle);
unsigned WlanEnumInterfaces(unsigned h, unsigned res, char *list);
unsigned WlanScan(unsigned h, char *guid, unsigned ssid, unsigned ie, unsigned res);
unsigned WlanGetNetworkBssList(unsigned h, char *guid, unsigned ssid, int bsstype, int secure, unsigned res,
                               char *list);
void WlanFreeMemory(char *p);
unsigned WlanCloseHandle(unsigned h, unsigned res);

#pragma import bcrypt.dll
int BCryptGenRandom(unsigned alg, char *buf, int n, int flags);

#pragma import kernel32.dll
void Sleep(unsigned ms);
int GetComputerNameA(char *buf, char *len);
char *GetModuleHandleA(char *name);
#ifdef __cplusplus
}
#endif

enum {
    WIFI_E_LINK = 0x7F6,
    WIFI_E_TIME = 0x7F7,
    WIFI_E_FILES = 0x7F9,
    WIFI_E_NONET = 0x7FA,  // the PC has no network connection (no adapter with an address)
    WIFI_E_PORT = 0x7FB,  // no UDP socket for this port
    WIFI_E_SEND = 0x7FC,  // sendto failed
    WIFI_E_SCAN = 0x7FD  // wifi_scan: the PC has no WiFi adapter
};

// a network of wifi_scan (as on the boards)
enum {
    WIFI_REC = 48,
    WIFI_BSSID = 0,
    WIFI_CHANNEL = 6,
    WIFI_RSSI = 7,
    WIFI_AUTH = 8,
    WIFI_SSID = 12
};

enum {
    WL_SOCKETS = 8,  // UDP ports at a time
    WL_QUEUE = 4,  // frames made here (ARP and echo replies) waiting for wifi_recv
    WL_FRAME = 1600
};

int wl_ready = 0;  // wl_start done: 1 the PC has a connection, -1 none
char wl_mac[8];
char wl_addr[16];  // the address, the mask, the router, the DNS server
char wl_wsa[512];  // WSADATA (400 bytes, on x64 and ARM64 408)
unsigned wl_icmp = 0;  // the handle of IcmpCreateFile
char wl_info[32768];  // GetAdaptersInfo, GetNetworkParams
char wl_len[4];  // their lengths, the one of an address (recvfrom), the index of GetBestInterface
unsigned wl_sock[8];  // the UDP sockets
int wl_port[8];  // the port of the program for each one
int wl_nsock = 0;
char wl_queue[6400];  // WL_QUEUE frames
int wl_qlen[4];
int wl_qhead = 0;
int wl_qcount = 0;
char wl_sa[16];  // a sockaddr_in
char wl_from[16];
char wl_set[264];  // an fd_set: the count, then the sockets (x64, ARM64: from +8, 8 bytes each: wl_fd_put)
char wl_tv[8];  // a timeval
char wl_one[4];
char wl_reply[1700];  // the answer of IcmpSendEcho
char wl_any[4];  // 0.0.0.0: a socket for every address of the PC

// ---------- bytes ----------

unsigned wl_le32(char *wl_p) {
    return (unsigned)wl_p[0] | ((unsigned)wl_p[1] << 8) | ((unsigned)wl_p[2] << 16) | ((unsigned)wl_p[3] << 24);
}

void wl_set32(char *wl_p, unsigned wl_v) {
    wl_p[0] = (int)(wl_v & 255);
    wl_p[1] = (int)((wl_v >> 8) & 255);
    wl_p[2] = (int)((wl_v >> 16) & 255);
    wl_p[3] = (int)(wl_v >> 24);
}

void wl_put16(char *wl_p, int wl_v) {
    wl_p[0] = (wl_v >> 8) & 255;
    wl_p[1] = wl_v & 255;
}

int wl_get16(char *wl_p) {
    return (wl_p[0] << 8) | wl_p[1];
}

void wl_copy(char *wl_d, char *wl_s, int wl_n) {
    for (int wl_i = 0; wl_i < wl_n; wl_i++)
        wl_d[wl_i] = wl_s[wl_i];
}

int wl_same4(char *wl_a, char *wl_b) {
    return wl_a[0] == wl_b[0] && wl_a[1] == wl_b[1] && wl_a[2] == wl_b[2] && wl_a[3] == wl_b[3];
}

// "192.168.1.20" into the 4 bytes at wl_ip; 1, or 0 when it is not an address
int wl_parse_ip(char *wl_s, char *wl_ip) {
    int wl_k = 0;
    for (int wl_part = 0; wl_part < 4; wl_part++) {
        int wl_v = 0;
        int wl_digits = 0;
        while (wl_s[wl_k] >= '0' && wl_s[wl_k] <= '9') {
            wl_v = wl_v * 10 + wl_s[wl_k] - '0';
            wl_k++;
            wl_digits++;
        }
        if (wl_digits == 0 || wl_v > 255)
            return 0;
        wl_ip[wl_part] = wl_v;
        if (wl_part < 3) {
            if (wl_s[wl_k] != '.')
                return 0;
            wl_k++;
        }
    }
    return 1;
}

// ---------- x86, x64 or ARM64 ----------

int wl_wide = -1;  // 1: the program is for x64 or ARM64, 0: for x86; -1: not looked yet

// 1 when the program is an exe of 64 bits (the machine in its own PE header: 0x8664 x64, 0xAA64 ARM64), 0 for x86
int wl_w64() {
    if (wl_wide < 0) {
        char *wl_b = GetModuleHandleA((char *)0);
        int wl_pe = (int)wl_le32(wl_b + 60);
        wl_wide = wl_b[wl_pe + 4] == 0x64 && (wl_b[wl_pe + 5] == 0xAA || wl_b[wl_pe + 5] == 0x86);
    }
    return wl_wide;
}

// socket wl_s as the socket wl_i of the fd_set wl_set (its count is at +0)
void wl_fd_put(int wl_i, unsigned wl_s) {
    if (wl_w64()) {
        wl_set32(wl_set + 8 + 8 * wl_i, wl_s);
        wl_set32(wl_set + 12 + 8 * wl_i, 0);
    } else
        wl_set32(wl_set + 4 + 4 * wl_i, wl_s);
}

unsigned wl_fd_get(int wl_i) {
    if (wl_w64())
        return wl_le32(wl_set + 8 + 8 * wl_i);
    return wl_le32(wl_set + 4 + 4 * wl_i);
}

// ---------- the connection of the PC ----------

// the adapter of the route to the internet (else the first one with an address): its MAC and addresses into wl_mac
// and wl_addr; the DNS server of Windows; 1, or 0 when there is none
int wl_adapter() {
    // the places in IP_ADAPTER_INFO and FIXED_INFO behind their pointers: on x64 and ARM64 these have 8 bytes
    int wl_w = wl_w64();
    int wl_at_mac = 404 + 4 * wl_w;
    int wl_at_index = 412 + 4 * wl_w;
    int wl_at_ip = 432 + 16 * wl_w;
    int wl_at_mask = 448 + 16 * wl_w;
    int wl_at_router = 472 + 24 * wl_w;
    unsigned wl_index = 0xFFFFFFFF;
    if (GetBestInterface(0x08080808, wl_len) == 0)
        wl_index = wl_le32(wl_len);
    wl_set32(wl_len, 32768);
    if (GetAdaptersInfo(wl_info, wl_len) != 0)
        return 0;
    int wl_found = 0;
    char *wl_a = wl_info;
    for (int wl_k = 0; wl_k < 40 && !wl_found; wl_k++) {
        // IP_ADAPTER_INFO (x86): +0 the next one, +400 the length of the MAC, +404 the MAC, +412 the index, +432 the
        // address (text), +448 the mask, +472 the first router; x64, ARM64: 408, 416, 448, 464, 496
        if (wl_le32(wl_a + wl_at_index) == wl_index ||
            (wl_index == 0xFFFFFFFF && wl_parse_ip(wl_a + wl_at_ip, wl_addr) && wl_addr[0] != 0)) {
            wl_parse_ip(wl_a + wl_at_ip, wl_addr);
            wl_parse_ip(wl_a + wl_at_mask, wl_addr + 4);
            wl_parse_ip(wl_a + wl_at_router, wl_addr + 8);
            wl_copy(wl_mac, wl_a + wl_at_mac, 6);
            wl_found = wl_addr[0] != 0;
        }
        unsigned wl_next = wl_le32(wl_a);
        if (wl_next == 0)
            break;
        wl_a = (char *)wl_next;
    }
    if (!wl_found)
        return 0;
    // FIXED_INFO: +272 the first DNS server (text); x64, ARM64: +280
    wl_set32(wl_len, 32768);
    if (GetNetworkParams(wl_info, wl_len) == 0)
        wl_parse_ip(wl_info + 272 + 8 * wl_w, wl_addr + 12);
    return 1;
}

// Winsock, ICMP and the addresses, the first time: 0, or WIFI_E_NONET when the PC has no connection
int wifi_start() {
    if (wl_ready == 0) {
        WSAStartup(0x0202, wl_wsa);
        wl_icmp = IcmpCreateFile();
        if (wl_adapter())
            wl_ready = 1;
        else
            wl_ready = -1;
    }
    if (wl_ready < 0)
        return WIFI_E_NONET;
    return 0;
}

// ---------- UDP sockets ----------

// the sockaddr_in of wl_ip (4 bytes) and wl_port into wl_sa
void wl_sockaddr(char *wl_ip, int wl_p) {
    for (int wl_i = 0; wl_i < 16; wl_i++)
        wl_sa[wl_i] = 0;
    wl_sa[0] = 2;  // AF_INET
    wl_put16(wl_sa + 2, wl_p);
    wl_copy(wl_sa + 4, wl_ip, 4);
}

// the socket of the program's port wl_p (made the first time: bound to it, or to another one when Windows has it);
// its place in wl_sock, -1 when there is none
int wl_udp(int wl_p) {
    for (int wl_i = 0; wl_i < wl_nsock; wl_i++) {
        if (wl_port[wl_i] == wl_p)
            return wl_i;
    }
    if (wl_nsock == WL_SOCKETS)
        return -1;
    unsigned wl_s = socket(2, 2, 17);
    if (wl_s == 0xFFFFFFFF)
        return -1;
    wl_set32(wl_one, 1);
    setsockopt(wl_s, 0xFFFF, 0x20, wl_one, 4);  // SO_BROADCAST
    wl_sockaddr(wl_any, wl_p);
    if (bind(wl_s, wl_sa, 16) != 0) {
        wl_sockaddr(wl_any, 0);
        if (bind(wl_s, wl_sa, 16) != 0) {
            closesocket(wl_s);
            return -1;
        }
    }
    wl_sock[wl_nsock] = wl_s;
    wl_port[wl_nsock] = wl_p;
    wl_nsock++;
    return wl_nsock - 1;
}

// a port for UDP packets of others (udp_listen of net.c): 0, or WIFI_E_PORT
int wifi_udp_listen(int wl_p) {
    if (wifi_start() != 0)
        return WIFI_E_NONET;
    if (wl_udp(wl_p) < 0)
        return WIFI_E_PORT;
    return 0;
}

// ---------- frames made here ----------

// a frame of wl_n bytes at wl_f into the queue for wifi_recv
void wl_queue_frame(char *wl_f, int wl_n) {
    if (wl_qcount == WL_QUEUE || wl_n > WL_FRAME)
        return;
    int wl_slot = (wl_qhead + wl_qcount) % WL_QUEUE;
    wl_copy(wl_queue + wl_slot * WL_FRAME, wl_f, wl_n);
    wl_qlen[wl_slot] = wl_n;
    wl_qcount++;
}

char wl_out[1600];  // a frame being made

// the Ethernet and IPv4 headers of a frame to us in wl_out: wl_n bytes of protocol wl_proto follow, from wl_src
void wl_headers(int wl_n, int wl_proto, char *wl_src, int wl_ttl) {
    wl_copy(wl_out, wl_mac, 6);
    for (int wl_i = 6; wl_i < 12; wl_i++)
        wl_out[wl_i] = 0;
    wl_put16(wl_out + 12, 0x0800);
    char *wl_ip = wl_out + 14;
    for (int wl_k = 0; wl_k < 20; wl_k++)
        wl_ip[wl_k] = 0;
    wl_ip[0] = 0x45;
    wl_put16(wl_ip + 2, 20 + wl_n);
    wl_ip[8] = wl_ttl;
    wl_ip[9] = wl_proto;
    wl_copy(wl_ip + 12, wl_src, 4);
    wl_copy(wl_ip + 16, wl_addr, 4);
}

// ARP without waiting: a request asks the ARP table of Windows (GetIpNetTable). When the address is not there, a
// UDP packet to it (port 9, discard) makes Windows ask by ARP itself, and the address waits in a list: wifi_recv
// looks into the table again every 20 ms and gives each answer as an ARP reply frame (3 seconds long). SendARP would
// wait up to 3 seconds for each address without a device (arpscan asks 254 of them).
enum { WL_PENDING = 256, WL_ARP_MS = 3000 };
char wl_pend_ip[1024];  // the addresses asked, 4 bytes each
int wl_pend_t[256];  // when
int wl_npend = 0;
int wl_arp_last = 0;  // the last look into the table
char wl_arptab[32768];  // MIB_IPNETTABLE: the count, then rows of 24 bytes (+4 the length of the MAC, +8 the MAC,
// +16 the address, +20 the type: 3 dynamic, 4 static; 2 invalid: no answer yet)
char wl_nine[4];  // the byte of the UDP packet

// the ARP reply frame for wl_ip with the MAC wl_m into the queue
void wl_arp_reply(char *wl_ip, char *wl_m) {
    wl_copy(wl_out, wl_mac, 6);
    wl_copy(wl_out + 6, wl_m, 6);
    wl_put16(wl_out + 12, 0x0806);
    wl_put16(wl_out + 14, 1);
    wl_put16(wl_out + 16, 0x0800);
    wl_out[18] = 6;
    wl_out[19] = 4;
    wl_put16(wl_out + 20, 2);  // an answer
    wl_copy(wl_out + 22, wl_m, 6);
    wl_copy(wl_out + 28, wl_ip, 4);
    wl_copy(wl_out + 32, wl_mac, 6);
    wl_copy(wl_out + 38, wl_addr, 4);
    wl_queue_frame(wl_out, 42);
}

// the waiting addresses in the ARP table of Windows (when wl_force, or 20 ms after the last look): each one found
// as a reply frame (as long as the queue has room), the ones older than 3 seconds dropped
void wl_arp_poll(int wl_force) {
    int wl_now = con_millis();
    if (!wl_force && wl_now - wl_arp_last < 20)
        return;
    wl_arp_last = wl_now;
    wl_set32(wl_len, 32768);
    if (GetIpNetTable(wl_arptab, wl_len, 0) != 0)
        return;
    int wl_rows = (int)wl_le32(wl_arptab);
    int wl_i = 0;
    while (wl_i < wl_npend) {
        char *wl_ip = wl_pend_ip + 4 * wl_i;
        int wl_found = 0;
        for (int wl_r = 0; wl_r < wl_rows && wl_r < 1300 && !wl_found; wl_r++) {
            char *wl_row = wl_arptab + 4 + 24 * wl_r;
            int wl_type = (int)wl_le32(wl_row + 20);
            if (wl_same4(wl_row + 16, wl_ip) && (wl_type == 3 || wl_type == 4) && wl_le32(wl_row + 4) == 6 &&
                (wl_row[8] | wl_row[9] | wl_row[10] | wl_row[11] | wl_row[12] | wl_row[13]) != 0) {
                if (wl_qcount == WL_QUEUE)
                    return;  // (the next look gives it)
                wl_arp_reply(wl_ip, wl_row + 8);
                wl_found = 1;
            }
        }
        if (wl_found || wl_now - wl_pend_t[wl_i] > WL_ARP_MS) {
            wl_npend--;  // the last one in its place
            wl_copy(wl_ip, wl_pend_ip + 4 * wl_npend, 4);
            wl_pend_t[wl_i] = wl_pend_t[wl_npend];
        } else {
            wl_i++;
        }
    }
}

// an ARP request (the frame at wl_f) for the address at wl_f + 38
void wl_arp(char *wl_f) {
    char *wl_ip = wl_f + 38;
    if (wl_same4(wl_ip, wl_addr)) {
        wl_arp_reply(wl_ip, wl_mac);
        return;
    }
    int wl_i = 0;
    while (wl_i < wl_npend && !wl_same4(wl_pend_ip + 4 * wl_i, wl_ip))
        wl_i++;
    if (wl_i == wl_npend) {
        if (wl_npend == WL_PENDING)
            return;
        wl_copy(wl_pend_ip + 4 * wl_npend, wl_ip, 4);
        wl_npend++;
    }
    wl_pend_t[wl_i] = con_millis();
    int wl_before = wl_npend;
    wl_arp_poll(1);
    if (wl_npend < wl_before)
        return;  // in the table already
    int wl_k = wl_udp(0);
    if (wl_k >= 0) {
        wl_sockaddr(wl_ip, 9);
        sendto(wl_sock[wl_k], wl_nine, 1, 0, wl_sa, 16);
    }
}

// an ICMP echo request (at wl_icmp_p, wl_n bytes) to wl_dst: IcmpSendEcho (up to 2 s); the echo reply as a frame
void wl_ping(char *wl_dst, char *wl_icmp_p, int wl_n) {
    int wl_data = wl_n - 8;
    if (wl_data < 0 || wl_data > 1400)
        return;
    // ICMP_ECHO_REPLY: +0 the address, +4 the status (0: an answer), +20 the time to live (x64, ARM64: +24, behind the
    // pointer to the data)
    if (IcmpSendEcho(wl_icmp, wl_le32(wl_dst), wl_icmp_p + 8, wl_data, 0, wl_reply, 1700, 2000) == 0)
        return;
    if (wl_le32(wl_reply + 4) != 0)
        return;
    wl_headers(wl_n, 1, wl_reply, wl_reply[20 + 4 * wl_w64()]);
    char *wl_e = wl_out + 34;
    wl_e[0] = 0;  // echo reply
    wl_e[1] = 0;
    wl_e[2] = 0;
    wl_e[3] = 0;
    wl_copy(wl_e + 4, wl_icmp_p + 4, 4);  // the identifier, the sequence number
    wl_copy(wl_e + 8, wl_icmp_p + 8, wl_data);
    wl_queue_frame(wl_out, 34 + wl_n);
}

// ---------- the entries for net.c ----------

// an Ethernet frame (destination, source, type, data) of wl_n bytes: done by Windows (see the top); 0 or the error
int wifi_send(char *wl_frame, int wl_n) {
    if (wifi_start() != 0)
        return WIFI_E_NONET;
    if (wl_n < 34)
        return 0;
    int wl_t = wl_get16(wl_frame + 12);
    if (wl_t == 0x0806) {
        if (wl_n >= 42 && wl_get16(wl_frame + 20) == 1)
            wl_arp(wl_frame);
        return 0;
    }
    if (wl_t != 0x0800)
        return 0;
    char *wl_ip = wl_frame + 14;
    int wl_ihl = (wl_ip[0] & 15) * 4;
    int wl_total = wl_get16(wl_ip + 2);
    char *wl_p = wl_ip + wl_ihl;
    if (wl_ip[9] == 1) {
        if (wl_p[0] == 8)
            wl_ping(wl_ip + 16, wl_p, wl_total - wl_ihl);
        return 0;
    }
    if (wl_ip[9] != 17)
        return 0;
    int wl_sport = wl_get16(wl_p);
    int wl_dport = wl_get16(wl_p + 2);
    int wl_len_udp = wl_get16(wl_p + 4) - 8;
    if (wl_dport == 5353 || wl_len_udp < 0)
        return 0;
    int wl_k = wl_udp(wl_sport);
    if (wl_k < 0)
        return WIFI_E_PORT;
    wl_sockaddr(wl_ip + 16, wl_dport);
    if (sendto(wl_sock[wl_k], wl_p + 8, wl_len_udp, 0, wl_sa, 16) < 0)
        return WIFI_E_SEND;
    return 0;
}

// the next frame (up to wl_max bytes into wl_buf), waiting up to wl_ms milliseconds: a frame made here (an ARP or
// echo reply), or a UDP packet to one of the sockets; its length, 0 when none came
int wl_udp_in(char *wl_buf, int wl_max, int wl_ms);
int wl_pop(char *wl_buf, int wl_max) {
    int wl_n = wl_qlen[wl_qhead];
    if (wl_n > wl_max)
        wl_n = wl_max;
    wl_copy(wl_buf, wl_queue + wl_qhead * WL_FRAME, wl_n);
    wl_qhead = (wl_qhead + 1) % WL_QUEUE;
    wl_qcount--;
    return wl_n;
}

int wifi_recv(char *wl_buf, int wl_max, int wl_ms) {
    if (wifi_start() != 0)
        return 0;
    int wl_t0 = con_millis();
    while (1) {
        if (wl_npend > 0)
            wl_arp_poll(0);
        if (wl_qcount > 0)
            return wl_pop(wl_buf, wl_max);
        int wl_step = wl_ms - (con_millis() - wl_t0);
        if (wl_step < 0)
            wl_step = 0;
        if (wl_npend > 0 && wl_step > 20)
            wl_step = 20;  // (the ARP table again then)
        int wl_n = wl_udp_in(wl_buf, wl_max, wl_step);
        if (wl_n > 0)
            return wl_n;
        if (con_millis() - wl_t0 >= wl_ms)
            return 0;
    }
    return 0;
}

// a UDP packet to one of the sockets within wl_ms milliseconds as a frame (the headers in front of its data): its
// length, 0 when none came
int wl_udp_in(char *wl_buf, int wl_max, int wl_ms) {
    if (wl_nsock == 0) {
        Sleep((unsigned)wl_ms);
        return 0;
    }
    wl_set32(wl_set, (unsigned)wl_nsock);
    for (int wl_i = 0; wl_i < wl_nsock; wl_i++)
        wl_fd_put(wl_i, wl_sock[wl_i]);
    wl_set32(wl_tv, (unsigned)(wl_ms / 1000));
    wl_set32(wl_tv + 4, (unsigned)(wl_ms % 1000 * 1000));
    if (select(0, wl_set, (char *)0, (char *)0, wl_tv) <= 0)
        return 0;
    unsigned wl_s = wl_fd_get(0);
    int wl_k = 0;
    while (wl_k < wl_nsock && wl_sock[wl_k] != wl_s)
        wl_k++;
    if (wl_k == wl_nsock)
        return 0;
    wl_set32(wl_len, 16);
    int wl_n = recvfrom(wl_s, wl_buf + 42, wl_max - 42, 0, wl_from, wl_len);
    if (wl_n < 0)
        return 0;  // (an error, as "port unreachable" of an earlier packet)
    // from the sender to the port of the program
    wl_headers(8 + wl_n, 17, wl_from + 4, 64);
    wl_copy(wl_buf, wl_out, 34);
    char *wl_u = wl_buf + 34;
    wl_copy(wl_u, wl_from + 2, 2);
    wl_put16(wl_u + 2, wl_port[wl_k]);
    wl_put16(wl_u + 4, 8 + wl_n);
    wl_put16(wl_u + 6, 0);
    return 42 + wl_n;
}

// the MAC of the adapter into the 6 bytes at wl_buf; 0
int wifi_mac(char *wl_buf) {
    wifi_start();
    wl_copy(wl_buf, wl_mac, 6);
    return 0;
}

// the addresses of the PC into the 16 bytes at wl_p: its address, the mask, the router, the DNS server; 1 when it has
// an address
int wifi_addresses(char *wl_p) {
    for (int wl_i = 0; wl_i < 16; wl_i++)
        wl_p[wl_i] = 0;
    if (wifi_start() != 0)
        return 0;
    wl_copy(wl_p, wl_addr, 16);
    return 1;
}

int wifi_get_ip(char *wl_p) {
    for (int wl_i = 0; wl_i < 4; wl_i++)
        wl_p[wl_i] = 0;
    if (wifi_start() != 0)
        return 0;
    wl_copy(wl_p, wl_addr, 4);
    return 1;
}

// Windows has the address (DHCP of Windows, or set by hand): dhcp_run takes it over (wifi_addresses); 1
int wifi_dhcp_by_service() {
    return 1;
}

// ---------- the connection: a PC has one already ----------

// (a scan needs no connection of the PC); 0
int wifi_on() {
    wifi_start();
    return 0;
}

int wifi_off() {
    return 0;
}

// the PC is connected (its own connection): 0, or WIFI_E_NONET
int wifi_connect(char *wl_ssid, char *wl_password) {
    return wifi_start();
}

int wifi_connect_saved() {
    return wifi_start();
}

int wifi_wait_connected(int wl_ms) {
    return wifi_start();
}

int wifi_disconnect() {
    return 0;
}

// bit 0: connected
int wifi_status() {
    return wifi_start() == 0;
}

// the network "kept": the connection of the PC
const char *wifi_saved_name() {
    return "the connection of the PC";
}

int wifi_saved(char *wl_name, char *wl_key) {
    wl_name[0] = 0;
    wl_key[0] = 0;
    return 0;
}

// a scan of the WiFi networks with the WiFi adapter of the PC (wlanapi.dll): WlanScan, 4 seconds, then the access
// points Windows heard (WlanGetNetworkBssList); up to wl_max of them into wl_buf, WIFI_REC bytes each, as on the
// boards; their number, or minus WIFI_E_SCAN when the PC has no WiFi adapter
char wl_wlan[16];  // the version of WlanOpenHandle, at +8 the handle (8 bytes on x64, ARM64)
char wl_pp[8];  // a pointer Windows gives (8 bytes on x64, ARM64)
int wl_ie_auth(char *wl_ie, int wl_n, int wl_privacy);
int wifi_scan(char *wl_buf, int wl_max) {
    if (WlanOpenHandle(2, 0, wl_wlan, wl_wlan + 8) != 0)
        return -WIFI_E_SCAN;
    unsigned wl_h = wl_le32(wl_wlan + 8);
    // WLAN_INTERFACE_INFO_LIST: the count, the index, then the first interface: its GUID (16 bytes)
    if (WlanEnumInterfaces(wl_h, 0, wl_pp) != 0) {
        WlanCloseHandle(wl_h, 0);
        return -WIFI_E_SCAN;
    }
    char *wl_ifs = (char *)wl_le32(wl_pp);
    if (wl_le32(wl_ifs) == 0) {
        WlanFreeMemory(wl_ifs);
        WlanCloseHandle(wl_h, 0);
        return -WIFI_E_SCAN;
    }
    char *wl_guid = wl_ifs + 8;
    WlanScan(wl_h, wl_guid, 0, 0, 0);
    Sleep(4000);  // (Windows tells the end of a scan only to a callback)
    int wl_count = 0;
    if (WlanGetNetworkBssList(wl_h, wl_guid, 0, 3, 0, 0, wl_pp) == 0) {
        // WLAN_BSS_LIST: the size, the count, then WLAN_BSS_ENTRY of 360 bytes: +0 the length of the SSID, +4 the
        // SSID, +40 the BSSID, +56 the RSSI (dBm), +88 the capabilities (bit 4: privacy), +92 the frequency (kHz),
        // +352 the place of the information elements in the entry, +356 their size
        char *wl_list = (char *)wl_le32(wl_pp);
        int wl_n = (int)wl_le32(wl_list + 4);
        for (int wl_i = 0; wl_i < wl_n && wl_count < wl_max; wl_i++) {
            char *wl_e = wl_list + 8 + 360 * wl_i;
            char *wl_r = wl_buf + WIFI_REC * wl_count;
            for (int wl_k = 0; wl_k < WIFI_REC; wl_k++)
                wl_r[wl_k] = 0;
            wl_copy(wl_r + WIFI_BSSID, wl_e + 40, 6);
            int wl_mhz = (int)(wl_le32(wl_e + 92) / 1000);
            int wl_ch = 0;
            if (wl_mhz == 2484)
                wl_ch = 14;
            else if (wl_mhz >= 2412 && wl_mhz < 2484)
                wl_ch = (wl_mhz - 2407) / 5;
            else if (wl_mhz >= 5000 && wl_mhz < 5950)
                wl_ch = (wl_mhz - 5000) / 5;
            else if (wl_mhz >= 5950)
                wl_ch = (wl_mhz - 5950) / 5;
            wl_r[WIFI_CHANNEL] = wl_ch;
            wl_r[WIFI_RSSI] = (int)(wl_le32(wl_e + 56) & 255);
            wl_r[WIFI_AUTH] = wl_ie_auth(wl_e + (int)wl_le32(wl_e + 352), (int)wl_le32(wl_e + 356), wl_e[88] & 16);
            int wl_len_ssid = (int)wl_le32(wl_e);
            if (wl_len_ssid > 32)
                wl_len_ssid = 32;
            wl_copy(wl_r + WIFI_SSID, wl_e + 4, wl_len_ssid);
            wl_count++;
        }
        WlanFreeMemory(wl_list);
    }
    WlanFreeMemory(wl_ifs);
    WlanCloseHandle(wl_h, 0);
    return wl_count;
}

// the protection of an access point from its information elements (wl_n bytes at wl_ie): the numbers of WIFI_AUTH
// (0 open, 1 WEP, 2 WPA, 3 WPA2, 4 WPA/WPA2, 5 WPA2 Enterprise, 6 WPA3, 7 WPA2/WPA3)
int wl_ie_auth(char *wl_ie, int wl_n, int wl_privacy) {
    int wl_wpa = 0;  // the element of WPA (221, 00:50:F2 type 1)
    int wl_rsn = 0;  // RSN (48): WPA2 or WPA3
    int wl_psk = 0;  // its key managements: 2 PSK, 8 SAE, 1 802.1X
    int wl_sae = 0;
    int wl_ent = 0;
    int wl_p = 0;
    while (wl_p + 2 <= wl_n) {
        int wl_id = wl_ie[wl_p];
        int wl_elen = wl_ie[wl_p + 1];
        char *wl_d = wl_ie + wl_p + 2;
        if (wl_p + 2 + wl_elen > wl_n)
            break;
        if (wl_id == 221 && wl_elen >= 4 && wl_d[0] == 0 && wl_d[1] == 0x50 && wl_d[2] == 0xF2 && wl_d[3] == 1)
            wl_wpa = 1;
        if (wl_id == 48 && wl_elen >= 8) {
            wl_rsn = 1;
            // version (2), group cipher (4), the pairwise ciphers (2 + 4 each), the key managements (2 + 4 each)
            int wl_q = 6;
            int wl_pc = wl_d[wl_q] | (wl_d[wl_q + 1] << 8);
            wl_q = wl_q + 2 + 4 * wl_pc;
            if (wl_q + 2 <= wl_elen) {
                int wl_ak = wl_d[wl_q] | (wl_d[wl_q + 1] << 8);
                for (int wl_a = 0; wl_a < wl_ak && wl_q + 6 + 4 * wl_a <= wl_elen; wl_a++) {
                    int wl_t = wl_d[wl_q + 5 + 4 * wl_a];
                    if (wl_t == 2 || wl_t == 6)
                        wl_psk = 1;
                    else if (wl_t == 8)
                        wl_sae = 1;
                    else if (wl_t == 1 || wl_t == 5)
                        wl_ent = 1;
                }
            }
        }
        wl_p = wl_p + 2 + wl_elen;
    }
    if (wl_rsn) {
        if (wl_sae && wl_psk)
            return 7;
        if (wl_sae)
            return 6;
        if (wl_ent && !wl_psk)
            return 5;
        if (wl_wpa)
            return 4;
        return 3;
    }
    if (wl_wpa)
        return 2;
    if (wl_privacy)
        return 1;
    return 0;
}

int wifi_trace(int wl_on) {
    return 0;
}

int wifi_wait(int wl_ms) {
    Sleep((unsigned)wl_ms);
    return 0;
}

int wifi_summary() {
    return 0;
}

// at the end of a program: the sockets closed; 0
int wifi_done() {
    for (int wl_i = 0; wl_i < wl_nsock; wl_i++)
        closesocket(wl_sock[wl_i]);
    wl_nsock = 0;
    return 0;
}

int wifi_millis() {
    return con_millis();
}

int wifi_set_ip(char *wl_p) {
    return 0;
}

// the pings (echo requests) that came to the PC since Windows started: Windows answers them itself and counts them
// (GetIcmpStatistics: MIB_ICMP, the echo requests in at +28); -1 when it says nothing. The firewall of Windows lets
// pings from other devices in only when its rule "File and Printer Sharing (Echo Request - ICMPv4-In)" is on.
char wl_icmpstat[112];
int wifi_pings() {
    if (GetIcmpStatistics(wl_icmpstat) != 0)
        return -1;
    return (int)wl_le32(wl_icmpstat + 28);
}

// the name of the PC (GetComputerNameA, in small letters): Windows answers mDNS for <name>.local itself; 1, or 0
// when there is none
int wifi_board_name(char *wl_s) {
    wl_set32(wl_len, 32);
    if (GetComputerNameA(wl_info, wl_len) == 0 || wl_info[0] == 0) {
        wl_s[0] = 0;
        return 0;
    }
    int wl_k = 0;
    while (wl_info[wl_k] != 0 && wl_k < 31) {
        int wl_c = wl_info[wl_k];
        if (wl_c >= 'A' && wl_c <= 'Z')
            wl_c = wl_c + 32;
        wl_s[wl_k] = wl_c;
        wl_k++;
    }
    wl_s[wl_k] = 0;
    return 1;
}

int wifi_login_set() {
    return 0;
}

int wifi_login_check(char *wl_p) {
    return 0;
}

// the start of the name net.c makes from the MAC ("pc-789a")
const char *wifi_name_prefix() {
    return "pc-";
}

// a random number of Windows (BCryptGenRandom, the random numbers for keys: tls.c takes its keys from here)
char wl_rand[4];
unsigned wifi_random() {
    BCryptGenRandom(0, wl_rand, 4, 2);  // BCRYPT_USE_SYSTEM_PREFERRED_RNG
    return wl_le32(wl_rand);
}

// a sentence for an error of the functions above
const char *wifi_error_text(int wl_r) {
    if (wl_r < 0)
        wl_r = 0 - wl_r;
    if (wl_r == 0)
        return "no error";
    if (wl_r == WIFI_E_NONET)
        return "the PC has no network connection (no adapter with an address)";
    if (wl_r == WIFI_E_PORT)
        return "no UDP socket for this port";
    if (wl_r == WIFI_E_SEND)
        return "Windows did not send the packet";
    if (wl_r == WIFI_E_SCAN)
        return "the PC has no WiFi adapter (or the service WLAN AutoConfig is off)";
    return "an error";
}

#pragma import kernel32.dll
