// TCP in C on Windows, for include "tcp.c" (it includes net.c): the functions of lib\tcp.c of the boards, done by the
// TCP of Windows (ws2_32.dll), so httpget.c, httpsget.c (tls.c) and webserver.c run on a PC too. One connection at a
// time, as a client or as a server.
//
//   int tcp_connect(ip, port)         a connection to ip (4 bytes) and port: 1 when it stands, else 0
//   tcp_listen(port)                  waits for a connection to port (a server) ...
//   int tcp_accept(ms)                ... up to ms milliseconds: 1 when one stands (its address in tcp_ip), else 0
//   int tcp_send(data, n)             the n bytes at data: n, or -1 (no connection)
//   int tcp_recv(buf, max, ms)        received bytes (up to max) into buf, waiting up to ms milliseconds for some:
//                                     their number, 0 when none came, -1 when the other side closed or there is no
//                                     connection
//   tcp_close()                       our end
//   int text_len(s)                   the bytes of a text up to its 0
//
// A server (tcp_listen) makes Windows ask once whether the program may be reached from the network (the firewall).
// The names of the locals here begin with tc_ (cBelle: a local may not have the name of a global of the program).
#include "net.c"

// a C++ compiler takes these by their names of C
#ifdef __cplusplus
extern "C" {
#endif
#pragma import ws2_32.dll
int connect(unsigned s, char *addr, int len);
int send(unsigned s, char *buf, int n, int flags);
int recv(unsigned s, char *buf, int n, int flags);
int listen(unsigned s, int backlog);
unsigned accept(unsigned s, char *addr, char *len);
int shutdown(unsigned s, int how);
#pragma import kernel32.dll
#ifdef __cplusplus
}
#endif

enum {
    TCP_CLOSED = 0,
    TCP_LISTEN = 1,
    TCP_SYN_SENT = 2,
    TCP_SYN_RCVD = 3,
    TCP_ESTABLISHED = 4,
    TCP_FIN_WAIT1 = 5,
    TCP_FIN_WAIT2 = 6,
    TCP_CLOSE_WAIT = 7,
    TCP_LAST_ACK = 8
};

enum {
    TCP_MSS = 1400,
    TCP_RBUF = 4096
};

int tcp_state = 0;
char tcp_ip[4];  // the other side
int tcp_rport = 0;
int tcp_lport = 0;  // our port
unsigned tcp_sock = 0xFFFFFFFF;  // the connection
unsigned tcp_lsock = 0xFFFFFFFF;  // the socket a server listens on
int tcp_lsock_port = 0;
char tcp_sa[16];

int text_len(char *s) {
    int n = 0;
    while (s[n] != 0)
        n++;
    return n;
}

// the socket tc_s readable within tc_ms milliseconds: 1, else 0
int tcp_wait(unsigned tc_s, int tc_ms) {
    wl_set32(wl_set, 1);
    wl_fd_put(0, tc_s);
    wl_set32(wl_tv, (unsigned)(tc_ms / 1000));
    wl_set32(wl_tv + 4, (unsigned)(tc_ms % 1000 * 1000));
    return select(0, wl_set, (char *)0, (char *)0, wl_tv) > 0;
}

void tcp_close();
int tcp_connect(char *tc_ip, int tc_port) {
    tcp_close();
    if (wifi_start() != 0)
        return 0;
    copy(tcp_ip, tc_ip, 4);
    tcp_rport = tc_port;
    unsigned tc_s = socket(2, 1, 6);
    if (tc_s == 0xFFFFFFFF)
        return 0;
    wl_sockaddr(tc_ip, tc_port);
    if (connect(tc_s, wl_sa, 16) != 0) {
        closesocket(tc_s);
        return 0;
    }
    tcp_sock = tc_s;
    tcp_state = TCP_ESTABLISHED;
    return 1;
}

void tcp_listen(int tc_port) {
    tcp_close();
    tcp_lport = tc_port;
    tcp_state = TCP_CLOSED;
    if (wifi_start() != 0)
        return;
    if (tcp_lsock != 0xFFFFFFFF && tcp_lsock_port != tc_port) {
        closesocket(tcp_lsock);
        tcp_lsock = 0xFFFFFFFF;
    }
    if (tcp_lsock == 0xFFFFFFFF) {
        unsigned tc_s = socket(2, 1, 6);
        if (tc_s == 0xFFFFFFFF)
            return;
        wl_sockaddr(wl_any, tc_port);
        if (bind(tc_s, wl_sa, 16) != 0 || listen(tc_s, 4) != 0) {
            closesocket(tc_s);
            return;
        }
        tcp_lsock = tc_s;
        tcp_lsock_port = tc_port;
    }
    tcp_state = TCP_LISTEN;
}

int tcp_accept(int tc_ms) {
    if (tcp_state == TCP_ESTABLISHED)
        return 1;
    if (tcp_state != TCP_LISTEN || !tcp_wait(tcp_lsock, tc_ms))
        return 0;
    wl_set32(wl_len, 16);
    unsigned tc_s = accept(tcp_lsock, tcp_sa, wl_len);
    if (tc_s == 0xFFFFFFFF)
        return 0;
    copy(tcp_ip, tcp_sa + 4, 4);
    tcp_rport = get16(tcp_sa + 2);
    tcp_sock = tc_s;
    tcp_state = TCP_ESTABLISHED;
    return 1;
}

int tcp_send(char *tc_data, int tc_n) {
    int tc_done = 0;
    while (tc_done < tc_n) {
        if (tcp_state != TCP_ESTABLISHED && tcp_state != TCP_CLOSE_WAIT)
            return -1;
        int tc_k = send(tcp_sock, tc_data + tc_done, tc_n - tc_done, 0);
        if (tc_k <= 0) {
            tcp_state = TCP_CLOSED;
            return -1;
        }
        tc_done += tc_k;
    }
    return tc_n;
}

int tcp_recv(char *tc_buf, int tc_max, int tc_ms) {
    if (tcp_state != TCP_ESTABLISHED)
        return -1;
    if (!tcp_wait(tcp_sock, tc_ms))
        return 0;
    int tc_k = recv(tcp_sock, tc_buf, tc_max, 0);
    if (tc_k <= 0) {
        tcp_state = TCP_CLOSE_WAIT;  // the other side closed (or the connection broke)
        return -1;
    }
    return tc_k;
}

void tcp_close() {
    if (tcp_sock != 0xFFFFFFFF) {
        shutdown(tcp_sock, 1);  // our FIN
        closesocket(tcp_sock);
        tcp_sock = 0xFFFFFFFF;
    }
    tcp_state = TCP_CLOSED;
}
