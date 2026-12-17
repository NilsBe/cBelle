// A small IP stack in C for the WiFi of every board, for include "net.c" (it includes wifi.c of the board):
// Ethernet frames through the station (wifi_send, wifi_recv), ARP, IPv4, ping (ICMP echo, both ways), UDP, DHCP, DNS.
//
//   net_init()                         our MAC; the addresses are zeros until DHCP
//   print_network()                    the line before wifi_connect_saved: "connecting to <name>", or "network:
//                                      <name> (connected)" when the console keeps the board in it already
//   int dhcp_run()                     DISCOVER, OFFER, REQUEST, ACK: net_ip, net_mask, net_gw, net_dns; 1 or 0
//   char *udp_payload()                where the data of a UDP packet to send go (up to 1400 bytes)
//   int udp_send(dst, sport, dport, n) sends them to dst (4 bytes): the MAC by ARP (the router's for another
//                                      network); 0 or minus one when ARP got no answer
//   int net_recv(ms)                   one frame, waiting for it up to ms milliseconds: ARP and ping are answered
//                                      here, a UDP packet for us gives its length (its data at rx + udp_off, the
//                                      ports in udp_sport, udp_dport, its sender's address at rx + udp_from); 0 else
//                                      (a TCP segment for us: tcp_got, for tcp.c)
//   arp_send(1, ip, zeros)             an ARP request to all: who has ip? Its answer (net_recv) sets arp_heard,
//                                      arp_heard_ip, arp_heard_mac
//   int ip_hop(dst)                   the MAC for a packet to dst into arp_mac (of the router when dst is in
//                                      another network) by ARP; 1 or 0
//   int dns_lookup(name, ip)           the IPv4 address of name ("ptbtime1.ptb.de") into the 4 bytes at ip, asked
//                                      the DNS server of DHCP; 1 or 0
//   net_set_name(name)                 the name of the board ("esp32"; net_init gives one from the MAC): DHCP tells
//                                      it to the router (option 12), mDNS answers for <name>.local
//   mdns_start()                       after dhcp_run: mDNS on, the name told to the network (twice, 1 s); from
//                                      then on net_recv answers questions for <name>.local ("ping esp32.local")
//   int udp_listen(port)              a port for UDP packets of others (needed on Windows, see below)
//   int ping_send(dst, seq, n)        an ICMP echo request (a ping) with n bytes of data to dst; 0, -1 when ARP got
//                                      no answer; its reply: net_recv sets ping_got = seq, ping_ttl, ping_from
//
// The tasks of the WiFi run only while the program is in the service (wifi_recv): a program calls net_recv again and
// again while it waits for something. The numbers of the protocols are big endian: put16, get16, put32, get32.
#include "wifi.c"

// the network the board keeps (wlan set in the console), before wifi_connect_saved: when the console keeps the board
// in it already, wifi_connect_saved only takes that connection (no second join)
void print_network() {
    int net_in = (wifi_status() & 1) != 0;
    if (net_in)
        con_print("network: ");
    else
        con_print("connecting to ");
    con_print(wifi_saved_name());
    if (net_in)
        con_println(" (connected)");
    else
        con_println("");
}

enum {
    ETH_HDR = 14,
    IP_HDR = 20,
    UDP_HDR = 8,
    TX_DATA = 42  // ETH_HDR + IP_HDR + UDP_HDR: the data of a UDP packet in tx
};

char net_mac[8];
char net_ip[4];
char net_mask[4];
char net_gw[4];
char net_dns[4];
char net_server[4];  // the DHCP server
int net_lease = 0;  // seconds
int net_id = 0;  // the identification of the IPv4 packets
char broadcast[8];  // FF:FF:FF:FF:FF:FF
char zeros[8];
char arp_ip[4];  // the address resolved last
char arp_mac[8];  // its MAC
int arp_done = 0;  // arp_mac is valid
int arp_heard = 0;  // an ARP answer came (net_recv): its sender in arp_heard_ip, arp_heard_mac; a
char arp_heard_ip[4];  // program that uses it sets arp_heard to 0 again
char arp_heard_mac[8];
char tx[1600];
char rx[1600];
int rx_n = 0;  // the length of the frame in rx
int udp_off = 0;  // the UDP packet net_recv gave: its data in rx
int udp_n = 0;  // their length
int udp_from = 0;  // the address of its sender in rx (4 bytes)
int udp_sport = 0;
int udp_dport = 0;
int tcp_got = 0;  // the frame in rx is a TCP segment for us (net_recv): at rx + tcp_off, tcp_n bytes
int tcp_off = 0;
int tcp_n = 0;
int dhcp_xid = 0;
char dhcp_offered[4];
enum { PING_ID = 0x6162 };  // the identifier of our echo requests ("ab")
int ping_got = -1;  // the sequence number of the last echo reply for us (net_recv), -1 none
int ping_ttl = 0;  // its time to live
char ping_from[4];  // its sender
char net_name[32];  // the name of the board in the network: DHCP (option 12) and mDNS (net_set_name)
int ip_ttl = 64;  // the time to live of the IPv4 packets we send
enum { MDNS_PORT = 5353 };
int mdns_on = 0;  // mdns_start was called: net_recv answers questions for <net_name>.local
char mdns_group[4];  // 224.0.0.251
char mdns_mac[8];  // 01:00:5E:00:00:FB, its MAC
char mdns_tx[400];  // the answers of mDNS: not in tx, where a packet of the program may wait for ARP
int mdns_count = 0;  // the answers sent

// ---------- bytes ----------

void put16(char *p, int v) {
    p[0] = (v >> 8) & 0xFF;
    p[1] = v & 0xFF;
}

int get16(char *p) {
    return (p[0] << 8) | p[1];
}

void put32(char *p, unsigned v) {
    p[0] = (int)(v >> 24);
    p[1] = (int)(v >> 16) & 0xFF;
    p[2] = (int)(v >> 8) & 0xFF;
    p[3] = (int)v & 0xFF;
}

unsigned get32(char *p) {
    return ((unsigned)p[0] << 24) | ((unsigned)p[1] << 16) | ((unsigned)p[2] << 8) | (unsigned)p[3];
}

void clear(char *p, int n) {
    for (int i = 0; i < n; i++)
        p[i] = 0;
}

void copy(char *d, const char *s, int n) {
    for (int i = 0; i < n; i++)
        d[i] = s[i];
}

int same(char *a, char *b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i])
            return 0;
    }
    return 1;
}

int is_zero(char *p, int n) {
    return same(p, zeros, n);
}

// the checksum of IPv4, ICMP and UDP over the n bytes at p: the ones' complement of the ones' complement sum of
// the 16-bit words (an odd last byte counts as the high byte of a word)
int checksum(char *p, int n) {
    int sum = 0;
    for (int i = 0; i < n / 2; i++)
        sum += get16(p + 2 * i);
    if (n & 1)
        sum += p[n - 1] << 8;
    while (sum >> 16 != 0)
        sum = (sum & 0xFFFF) + (sum >> 16);
    return sum ^ 0xFFFF;
}

// ---------- Ethernet, IPv4, UDP ----------

void net_set_name(const char *md_s);
int md_hexdigit(int v);
void net_init() {
    wifi_mac(net_mac);
    for (int i = 0; i < 6; i++)
        broadcast[i] = 0xFF;
    clear(net_ip, 4);
    clear(net_mask, 4);
    clear(net_gw, 4);
    clear(net_dns, 4);
    arp_done = 0;
    // the name of the board: the one of name set in the console, else one from the MAC ("esp32-789a"); net_set_name
    // gives another one
    if (wifi_board_name(net_name) == 0) {
        net_set_name(wifi_name_prefix());
        int md_n = 0;
        while (net_name[md_n] != 0)
            md_n++;
        for (int md_k = 0; md_k < 2; md_k++) {
            int md_b = net_mac[4 + md_k];
            net_name[md_n + 2 * md_k] = md_hexdigit(md_b >> 4);
            net_name[md_n + 1 + 2 * md_k] = md_hexdigit(md_b & 15);
        }
        net_name[md_n + 4] = 0;
    }
}

// the Ethernet header of a frame in tx: to dst, from us, of type t (0x0800 IPv4, 0x0806 ARP)
void eth_header(char *dst, int t) {
    copy(tx, dst, 6);
    copy(tx + 6, net_mac, 6);
    put16(tx + 12, t);
}

// an IPv4 header at p: n bytes follow it, of protocol proto (1 ICMP, 17 UDP), from src to dst
void ip_header(char *p, int n, int proto, char *src, char *dst) {
    clear(p, IP_HDR);
    p[0] = 0x45;  // version 4, a header of 5 words
    put16(p + 2, IP_HDR + n);
    net_id++;
    put16(p + 4, net_id);
    p[8] = ip_ttl;  // time to live
    p[9] = proto;
    copy(p + 12, src, 4);
    copy(p + 16, dst, 4);
    put16(p + 10, checksum(p, IP_HDR));
}

// the data of a UDP packet to send: put them here, then udp_send
char *udp_payload() {
    return tx + TX_DATA;
}

// the UDP packet with the n bytes at udp_payload() from src_ip to dst_ip (its MAC dst_mac), the ports sport and
// dport; 0 or the error of the WiFi
int udp_send_raw(char *dst_ip, char *dst_mac, char *src_ip, int sport, int dport, int n) {
    eth_header(dst_mac, 0x0800);
    ip_header(tx + ETH_HDR, UDP_HDR + n, 17, src_ip, dst_ip);
    char *u = tx + ETH_HDR + IP_HDR;
    put16(u, sport);
    put16(u + 2, dport);
    put16(u + 4, UDP_HDR + n);
    put16(u + 6, 0);  // no checksum (IPv4 allows that)
    return wifi_send(tx, TX_DATA + n);
}

// the next hop of a packet to dst: dst itself in our network, else the router
char *ip_next(char *dst) {
    for (int i = 0; i < 4; i++) {
        if ((dst[i] & net_mask[i]) != (net_ip[i] & net_mask[i]))
            return net_gw;
    }
    return dst;
}

// the MAC for a packet to dst into arp_mac: the one kept, or ARP (2 seconds); 1 or 0
int arp_resolve(char *ip, int ms);
int ip_hop(char *dst) {
    char *hop = ip_next(dst);
    if (arp_done && same(arp_ip, hop, 4))
        return 1;
    return arp_resolve(hop, 2000);
}

// the UDP packet with the n bytes at udp_payload() to dst, the ports sport and dport: the MAC of dst (of the router
// when dst is in another network) by ARP; 0, -1 when ARP got no answer, else the error of the WiFi
int udp_send(char *dst, int sport, int dport, int n) {
    if (same(dst, broadcast, 4))
        return udp_send_raw(dst, broadcast, net_ip, sport, dport, n);
    if (!ip_hop(dst))
        return -1;
    return udp_send_raw(dst, arp_mac, net_ip, sport, dport, n);
}

// a port for UDP packets of others (a server: udpecho.c): a board sees every packet anyway; on Windows the packets
// for the port come only after this (lib\windows\wifi.c opens a socket for it); 0, or the error
int udp_listen(int port) {
    return wifi_udp_listen(port);
}

// ---------- ping ----------

// an ICMP echo request to dst: type 8, code 0, the checksum, our identifier, the sequence number seq, then n bytes
// of data ("abcd..."); 0, -1 when ARP got no answer, else the error of the WiFi
int ping_send(char *dst, int seq, int n) {
    if (n > 1400)
        n = 1400;
    if (!ip_hop(dst))
        return -1;
    eth_header(arp_mac, 0x0800);
    ip_header(tx + ETH_HDR, 8 + n, 1, net_ip, dst);
    char *icmp = tx + ETH_HDR + IP_HDR;
    icmp[0] = 8;  // echo request
    icmp[1] = 0;
    put16(icmp + 2, 0);
    put16(icmp + 4, PING_ID);
    put16(icmp + 6, seq);
    for (int i = 0; i < n; i++)
        icmp[8 + i] = 'a' + i % 23;
    put16(icmp + 2, checksum(icmp, 8 + n));
    return wifi_send(tx, ETH_HDR + IP_HDR + 8 + n);
}

// ---------- ARP ----------

// an ARP packet (op 1 a request to all, 2 an answer to target_mac) about target_ip
void arp_send(int op, char *target_ip, char *target_mac) {
    if (op == 1)
        eth_header(broadcast, 0x0806);
    else
        eth_header(target_mac, 0x0806);
    char *a = tx + ETH_HDR;
    put16(a, 1);  // Ethernet
    put16(a + 2, 0x0800);  // IPv4
    a[4] = 6;  // a MAC has 6 bytes
    a[5] = 4;  // an address 4
    put16(a + 6, op);
    copy(a + 8, net_mac, 6);
    copy(a + 14, net_ip, 4);
    copy(a + 18, target_mac, 6);
    copy(a + 24, target_ip, 4);
    wifi_send(tx, 42);
}

// the MAC of ip into arp_mac (arp_ip = ip): a request, then its answer within ms milliseconds; 1 or 0 (the frames
// that come meanwhile are handled by net_recv, UDP packets are lost)
int net_recv(int ms);
int arp_resolve(char *ip, int ms) {
    copy(arp_ip, ip, 4);
    arp_done = 0;
    arp_send(1, ip, zeros);
    for (int i = 0; i < ms / 10; i++) {
        net_recv(10);
        if (arp_done)
            return 1;
    }
    return 0;
}

// an ARP packet came (at rx + ETH_HDR): a request for our address is answered, an answer for arp_ip is kept
void arp_in() {
    char *a = rx + ETH_HDR;
    if (get16(a + 2) != 0x0800 || a[4] != 6 || a[5] != 4)
        return;
    int op = get16(a + 6);
    if (op == 1 && same(a + 24, net_ip, 4) && !is_zero(net_ip, 4)) {
        arp_send(2, a + 14, a + 8);
    } else if (op == 2) {
        // every answer: for a program that listens (arpscan.c)
        copy(arp_heard_ip, a + 14, 4);
        copy(arp_heard_mac, a + 8, 6);
        arp_heard = 1;
        if (same(a + 14, arp_ip, 4)) {
            copy(arp_mac, a + 8, 6);
            arp_done = 1;
        }
    }
}

// ---------- receiving ----------

// an ICMP echo request (a ping) at rx + off came: the same packet back as an echo reply
void ping_reply(int off, int n) {
    copy(tx, rx, rx_n);
    copy(tx, rx + 6, 6);  // back to its sender
    copy(tx + 6, net_mac, 6);
    char *ip = tx + ETH_HDR;
    copy(ip + 12, rx + ETH_HDR + 16, 4);
    copy(ip + 16, rx + ETH_HDR + 12, 4);
    ip[8] = 64;
    put16(ip + 10, 0);
    put16(ip + 10, checksum(ip, IP_HDR));
    char *icmp = tx + off;
    icmp[0] = 0;  // echo reply
    put16(icmp + 2, 0);
    put16(icmp + 2, checksum(icmp, n));
    wifi_send(tx, rx_n);
}

// one frame, waiting for it up to ms milliseconds: a UDP packet for us gives the length of its data (rx + udp_off,
// udp_sport, udp_dport, rx + udp_from), anything else 0 (ARP and pings are answered here)
void mdns_in();
int net_recv(int ms) {
    tcp_got = 0;
    rx_n = wifi_recv(rx, 1600, ms);
    if (rx_n < ETH_HDR)
        return 0;
    if (rx_n > 1600)
        rx_n = 1600;
    int t = get16(rx + 12);
    if (t == 0x0806) {
        if (rx_n >= 42)
            arp_in();
        return 0;
    }
    if (t != 0x0800)
        return 0;
    char *ip = rx + ETH_HDR;
    if (ip[0] >> 4 != 4)
        return 0;
    int ihl = (ip[0] & 15) * 4;
    int total = get16(ip + 2);
    if (total > rx_n - ETH_HDR)
        return 0;
    // for us: our address, the broadcast, or anything while we have no address (DHCP)
    int md_for_us = same(ip + 16, net_ip, 4) || same(ip + 16, broadcast, 4) || is_zero(net_ip, 4);
    if (mdns_on && same(ip + 16, mdns_group, 4))
        md_for_us = 1;  // mDNS
    if (!md_for_us)
        return 0;
    if (ip[9] == 1) {
        char *icmp = ip + ihl;
        if (icmp[0] == 8 && !is_zero(net_ip, 4)) {
            ping_reply(ETH_HDR + ihl, total - ihl);
        } else if (icmp[0] == 0 && total - ihl >= 8 && get16(icmp + 4) == PING_ID) {
            ping_got = get16(icmp + 6);
            ping_ttl = ip[8];
            copy(ping_from, ip + 12, 4);
        }
        return 0;
    }
    if (ip[9] == 6) {
        if (same(ip + 16, net_ip, 4) && total - ihl >= 20) {
            tcp_got = 1;
            tcp_off = ETH_HDR + ihl;
            tcp_n = total - ihl;
        }
        return 0;
    }
    if (ip[9] != 17)
        return 0;
    char *u = ip + ihl;
    int n = get16(u + 4) - UDP_HDR;
    if (n < 0 || n > total - ihl - UDP_HDR)
        return 0;
    udp_sport = get16(u);
    udp_dport = get16(u + 2);
    udp_off = ETH_HDR + ihl + UDP_HDR;
    udp_from = ETH_HDR + 12;
    udp_n = n;
    if (mdns_on && udp_dport == MDNS_PORT) {
        mdns_in();
        return 0;
    }
    return n;
}

// ---------- DNS ----------

enum { DNS_PORT = 53000 };  // our port for the questions
int dns_id = 0;

// the place behind the name at p in the DNS message d (n bytes): labels up to a 0, or a pointer (2 bytes) at the
// end; -1 when it runs past the end
int dns_skip_name(char *d, int p, int n) {
    while (p < n) {
        int c = d[p];
        if (c == 0)
            return p + 1;
        if ((c & 0xC0) == 0xC0)
            return p + 2;
        p += 1 + c;
    }
    return -1;
}

// the IPv4 address of name into the 4 bytes at ip: a question for its A record to the DNS server of DHCP, the first
// A record of the answer (3 tries, 2 seconds each); 1 or 0
int dns_lookup(char *name, char *ip) {
    if (is_zero(net_dns, 4))
        return 0;
    for (int attempt = 0; attempt < 3; attempt++) {
        dns_id++;
        char *q = udp_payload();
        clear(q, 12);
        put16(q, 0x6100 + (dns_id & 0xFF));
        q[2] = 1;  // recursion desired
        put16(q + 4, 1);  // one question
        // the name as labels: "ptbtime1.ptb.de" is 8 ptbtime1 3 ptb 2 de 0
        int p = 12;
        int start = 0;
        int i = 0;
        while (1) {
            int c = name[i];
            if (c == '.' || c == 0) {
                q[p] = i - start;
                copy(q + p + 1, name + start, i - start);
                p += 1 + i - start;
                start = i + 1;
                if (c == 0)
                    break;
            }
            i++;
            if (i > 250)
                return 0;
        }
        q[p] = 0;
        put16(q + p + 1, 1);  // type A
        put16(q + p + 3, 1);  // class IN
        int n = p + 5;
        if (udp_send(net_dns, DNS_PORT, 53, n) != 0)
            continue;
        for (int t = 0; t < 20; t++) {
            n = net_recv(100);
            if (n < 12 || udp_sport != 53 || udp_dport != DNS_PORT)
                continue;
            char *d = rx + udp_off;
            if (get16(d) != 0x6100 + (dns_id & 0xFF))
                continue;
            if ((d[3] & 15) != 0)
                return 0;  // the server knows no such name
            int answers = get16(d + 6);
            p = 12;
            int k = 0;
            for (k = 0; k < get16(d + 4); k++) {
                p = dns_skip_name(d, p, n);
                if (p < 0)
                    return 0;
                p += 4;
            }
            for (k = 0; k < answers; k++) {
                p = dns_skip_name(d, p, n);
                if (p < 0 || p + 10 > n)
                    return 0;
                int typ = get16(d + p);
                int size = get16(d + p + 8);
                p += 10;
                if (typ == 1 && size == 4 && p + 4 <= n) {
                    copy(ip, d + p, 4);
                    return 1;
                }
                p += size;
            }
            return 0;
        }
    }
    return 0;
}

// ---------- the name of the board, mDNS ----------

int md_hexdigit(int v) {
    if (v < 10)
        return '0' + v;
    return 'a' + v - 10;
}

int md_lower(int c) {
    if (c >= 'A' && c <= 'Z')
        return c + 32;
    return c;
}

// the name of the board (up to 31 characters: letters, digits, '-') for DHCP (option 12; call it before dhcp_run)
// and mDNS (<name>.local); net_init gives it the one of name set, else one from the MAC ("esp32-789a")
void net_set_name(const char *md_s) {
    int md_k = 0;
    while (md_s[md_k] != 0 && md_k < 31) {
        net_name[md_k] = md_s[md_k];
        md_k++;
    }
    net_name[md_k] = 0;
}

// the md_c bytes at md_a are the text md_t (big or small letters alike)
int md_label_is(char *md_a, int md_c, const char *md_t) {
    for (int md_k = 0; md_k < md_c; md_k++) {
        if (md_t[md_k] == 0 || md_lower(md_a[md_k]) != md_lower(md_t[md_k]))
            return 0;
    }
    return md_t[md_c] == 0;
}

// the name at md_p of the message md_d (md_n bytes) is <net_name>.local (its labels; pointers followed)
int md_is_ours(char *md_d, int md_p, int md_n) {
    int md_part = 0;  // 0: our name next, 1: "local", 2: the end
    int md_hops = 0;
    while (md_p < md_n) {
        int md_c = md_d[md_p];
        if ((md_c & 0xC0) == 0xC0) {
            if (md_p + 1 >= md_n || md_hops > 8)
                return 0;
            md_p = ((md_c & 0x3F) << 8) | md_d[md_p + 1];
            md_hops++;
            continue;
        }
        if (md_c == 0)
            return md_part == 2;
        if (md_p + 1 + md_c > md_n)
            return 0;
        if (md_part == 0) {
            if (!md_label_is(md_d + md_p + 1, md_c, net_name))
                return 0;
        } else if (md_part == 1) {
            if (!md_label_is(md_d + md_p + 1, md_c, "local"))
                return 0;
        } else {
            return 0;
        }
        md_part++;
        md_p += 1 + md_c;
    }
    return 0;
}

// <net_name>.local as labels at md_p: the place behind it
char *md_put_name(char *md_p) {
    int md_k = 0;
    while (net_name[md_k] != 0)
        md_k++;
    md_p[0] = md_k;
    copy(md_p + 1, net_name, md_k);
    md_p = md_p + 1 + md_k;
    md_p[0] = 5;
    copy(md_p + 1, "local", 5);
    md_p[6] = 0;
    return md_p + 7;
}

// our A record (<net_name>.local = net_ip) in an answer: to all (224.0.0.251:5353, the class with its bit "flush the
// cache", 120 s) or, md_legacy, to a resolver that asked from another port than 5353 (its id md_id and its question
// of type md_type again, 10 s, as RFC 6762 wants it); the frame in mdns_tx
void md_send(int md_legacy, int md_type, char *md_ip, char *md_mac, int md_port, int md_id) {
    char *md_u = mdns_tx + TX_DATA;
    clear(md_u, 12);
    put16(md_u, md_id);
    put16(md_u + 2, 0x8400);  // an answer, authoritative
    put16(md_u + 6, 1);  // one record
    char *md_p = md_u + 12;
    if (md_legacy) {
        put16(md_u + 4, 1);  // the question again
        md_p = md_put_name(md_p);
        put16(md_p, md_type);
        put16(md_p + 2, 1);
        md_p = md_p + 4;
    }
    md_p = md_put_name(md_p);
    put16(md_p, 1);  // type A
    if (md_legacy) {
        put16(md_p + 2, 1);  // class IN
        put32(md_p + 4, 10);
    } else {
        put16(md_p + 2, 0x8001);  // class IN, flush the cache
        put32(md_p + 4, 120);
    }
    put16(md_p + 8, 4);
    copy(md_p + 10, net_ip, 4);
    int md_n = md_p + 14 - md_u;
    copy(mdns_tx, md_mac, 6);
    copy(mdns_tx + 6, net_mac, 6);
    put16(mdns_tx + 12, 0x0800);
    ip_ttl = 255;  // mDNS: the time to live 255 (a sign that it comes from this network)
    ip_header(mdns_tx + ETH_HDR, UDP_HDR + md_n, 17, net_ip, md_ip);
    ip_ttl = 64;
    char *md_h = mdns_tx + ETH_HDR + IP_HDR;
    put16(md_h, MDNS_PORT);
    put16(md_h + 2, md_port);
    put16(md_h + 4, UDP_HDR + md_n);
    put16(md_h + 6, 0);
    wifi_send(mdns_tx, TX_DATA + md_n);
    mdns_count++;
}

// a packet to port 5353 came (net_recv, at rx + udp_off): a question for our A record (type A or ANY, class IN) is
// answered; answers of others are let be
void mdns_in() {
    char *md_d = rx + udp_off;
    int md_n = udp_n;
    if (md_n < 12 || (md_d[2] & 0x80) != 0)
        return;
    int md_p = 12;
    for (int md_i = 0; md_i < get16(md_d + 4); md_i++) {
        int md_ours = md_is_ours(md_d, md_p, md_n);
        md_p = dns_skip_name(md_d, md_p, md_n);
        if (md_p < 0 || md_p + 4 > md_n)
            return;
        int md_t = get16(md_d + md_p);
        int md_c = get16(md_d + md_p + 2) & 0x7FFF;
        md_p += 4;
        if (md_ours && md_c == 1 && (md_t == 1 || md_t == 255)) {
            if (udp_sport != MDNS_PORT)
                md_send(1, md_t, rx + udp_from, rx + 6, udp_sport, get16(md_d));
            else
                md_send(0, 1, mdns_group, mdns_mac, MDNS_PORT, 0);
            return;
        }
    }
}

// mDNS on (after dhcp_run): net_recv answers questions for <net_name>.local from now on; first the name is told to
// all twice, a second apart
void mdns_start() {
    mdns_group[0] = 224;
    mdns_group[1] = 0;
    mdns_group[2] = 0;
    mdns_group[3] = 251;
    mdns_mac[0] = 0x01;
    mdns_mac[1] = 0x00;
    mdns_mac[2] = 0x5E;
    mdns_mac[3] = 0x00;
    mdns_mac[4] = 0x00;
    mdns_mac[5] = 0xFB;
    mdns_on = 1;
    md_send(0, 1, mdns_group, mdns_mac, MDNS_PORT, 0);
    int md_t0 = wifi_millis();
    while (wifi_millis() - md_t0 < 1000)
        net_recv(20);
    md_send(0, 1, mdns_group, mdns_mac, MDNS_PORT, 0);
}

// ---------- DHCP ----------

// a DHCP message of type t (1 DISCOVER, 3 REQUEST) at udp_payload(); its length
int dhcp_message(int t) {
    char *d = udp_payload();
    clear(d, 300);
    d[0] = 1;  // BOOTREQUEST
    d[1] = 1;  // Ethernet
    d[2] = 6;
    put32(d + 4, (unsigned)dhcp_xid);
    d[10] = 0x80;  // answer by broadcast
    copy(d + 28, net_mac, 6);
    char *o = d + 236;
    o[0] = 0x63;  // the magic cookie
    o[1] = 0x82;
    o[2] = 0x53;
    o[3] = 0x63;
    o[4] = 53;  // the type
    o[5] = 1;
    o[6] = t;
    o[7] = 55;  // the parameters we want: subnet mask, router, DNS
    o[8] = 3;
    o[9] = 1;
    o[10] = 3;
    o[11] = 6;
    o = o + 12;
    if (t == 3) {
        o[0] = 50;  // the address offered
        o[1] = 4;
        copy(o + 2, dhcp_offered, 4);
        o[6] = 54;  // the server
        o[7] = 4;
        copy(o + 8, net_server, 4);
        o = o + 12;
    }
    // our name (the router shows it in its list, and its DNS may know it: esp32.fritz.box)
    int md_k = 0;
    while (net_name[md_k] != 0)
        md_k++;
    if (md_k > 0) {
        o[0] = 12;
        o[1] = md_k;
        copy(o + 2, net_name, md_k);
        o = o + 2 + md_k;
    }
    o[0] = 255;
    return 240 + (o + 1 - d - 240);
}

// the next DHCP answer of type t for our xid within ms milliseconds: 1 (the packet at rx + udp_off) or 0
int dhcp_option(char *d, int n, int code);
int dhcp_wait(int t, int ms) {
    for (int i = 0; i < ms / 100; i++) {
        int n = net_recv(100);
        if (n < 240 || udp_dport != 68)
            continue;
        char *d = rx + udp_off;
        if (d[0] != 2 || get32(d + 4) != (unsigned)dhcp_xid)
            continue;
        if (dhcp_option(d, n, 53) >= 0 && rx[dhcp_option(d, n, 53)] == t)
            return 1;
    }
    return 0;
}

// the place of the value of option code in the DHCP packet d (n bytes) in rx, -1 if it is not there
int dhcp_option(char *d, int n, int code) {
    int p = 240;
    while (p < n) {
        int c = d[p];
        if (c == 255)
            return -1;
        if (c == 0) {
            p++;
            continue;
        }
        if (c == code)
            return udp_off + p + 2;
        p += 2 + d[p + 1];
    }
    return -1;
}

// an address: DISCOVER to all, the OFFER, REQUEST, the ACK; net_ip, net_mask, net_gw, net_dns, net_lease; 1 or 0
char dhcp_addr16[16];
int dhcp_run() {
    // the WiFi service of the board gets the address itself (the ESP32-C3): its addresses, the frames go on
    if (wifi_dhcp_by_service()) {
        int d_t0 = wifi_millis();
        while (wifi_addresses(dhcp_addr16) == 0) {
            if (wifi_millis() - d_t0 > 20000)
                return 0;
            net_recv(100);
        }
        copy(net_ip, dhcp_addr16, 4);
        copy(net_mask, dhcp_addr16 + 4, 4);
        copy(net_gw, dhcp_addr16 + 8, 4);
        copy(net_dns, dhcp_addr16 + 12, 4);
        return 1;
    }
    clear(net_ip, 4);
    dhcp_xid = (int)wifi_random();  // a new transaction: a random xid (the same one each time looked to a router
    // like the repetition of one it had answered already, for the program before)
    int got = 0;
    int t = 0;
    int n = 0;
    for (t = 0; t < 3; t++) {
        n = dhcp_message(1);
        udp_send_raw(broadcast, broadcast, zeros, 68, 67, n);
        if (dhcp_wait(2, 2000)) {
            got = 1;
            break;
        }
    }
    if (!got)
        return 0;
    char *d = rx + udp_off;
    copy(dhcp_offered, d + 16, 4);
    int o = dhcp_option(d, udp_n, 54);
    if (o < 0)
        return 0;
    copy(net_server, rx + o, 4);
    got = 0;
    for (t = 0; t < 3; t++) {
        n = dhcp_message(3);
        udp_send_raw(broadcast, broadcast, zeros, 68, 67, n);
        if (dhcp_wait(5, 2000)) {
            got = 1;
            break;
        }
    }
    if (!got)
        return 0;
    d = rx + udp_off;
    copy(net_ip, d + 16, 4);
    o = dhcp_option(d, udp_n, 1);
    if (o >= 0)
        copy(net_mask, rx + o, 4);
    o = dhcp_option(d, udp_n, 3);
    if (o >= 0)
        copy(net_gw, rx + o, 4);
    o = dhcp_option(d, udp_n, 6);
    if (o >= 0)
        copy(net_dns, rx + o, 4);
    o = dhcp_option(d, udp_n, 51);
    if (o >= 0)
        net_lease = (int)get32(rx + o);
    wifi_set_ip(net_ip);  // the service answers ARP and ping for it from now on (on core 1)
    return 1;
}
