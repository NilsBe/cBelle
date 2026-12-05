// A TLS 1.3 client (RFC 8446) for the WiFi of every board: include "tls.c" (it includes tcp.c and
// tls_core.c). One connection at a time, TLS_CHACHA20_POLY1305_SHA256 with X25519. Stage S4 of the roadmap
// httpsget: the certificate of the server is NOT checked yet. The connection is encrypted, but whoever sits between
// the board and the server could pose as the server.
//
//   int tls_connect(ip, port, host)   TCP to ip (4 bytes) and port, then the handshake with host (the name for SNI):
//                                     TLS_OK, or an error (tls_error_text; TLS_ALERT: the number in tls_alert)
//   int tls_send(data, n)             the n bytes at data, in records: n, or -1
//   int tls_recv(buf, max, ms)        received data (up to max bytes) into buf, waiting up to ms milliseconds:
//                                     their number, 0 when none came, -1 when the server closed the connection
//   tls_close()                       close_notify to the server, then TCP closed
//
// The handshake: our ClientHello (our X25519 key made first: about 0.8 s on an ESP32); the ServerHello (its key: the
// shared secret, again 0.8 s); then the encrypted messages of the server (EncryptedExtensions, Certificate,
// CertificateVerify, Finished; its Finished checked); our change_cipher_spec (for middleboxes) and our Finished.
// After that the records of application data; a NewSessionTicket of the server is passed over.
#include "tcp.c"
#include "tls_core.c"

enum {
    TLS_WAIT = 10000,  // how long a record (once begun) or an answer in the handshake may take: ms
    TLS_CHUNK = 1024  // the most data in a record we send
};
char tls_rec[16645];  // a record of the server: the header, 16384 bytes and 256 more at most
char tls_out[1060];  // a record of ours
int tls_rpos = 0;  // tls_recv: the data of the record in tls_rec from tls_rpos to tls_rend
int tls_rend = 0;
int tls_up = 0;  // the handshake is done, the connection stands
int tls_alert = 0;  // the number of the last alert of the server (0: close_notify, 40: handshake_failure ...)

// n bytes into p: 1; 0 when none came within ms milliseconds; -1 when the connection ended (or no more came within
// TLS_WAIT once some had)
int tls_read(char *tl_p, int tl_n, int tl_ms) {
    int tl_have = 0;
    int tl_t0 = wifi_millis();
    while (tl_have < tl_n) {
        int tl_k = tcp_recv(tl_p + tl_have, tl_n - tl_have, 100);
        if (tl_k < 0)
            return -1;
        tl_have += tl_k;
        if (tl_k == 0) {
            if (tl_have == 0 && wifi_millis() - tl_t0 >= tl_ms)
                return 0;
            if (tl_have > 0 && wifi_millis() - tl_t0 >= tl_ms + TLS_WAIT)
                return -1;
        }
    }
    return 1;
}

// a record into tls_rec: its length (with the header); 0 when none came within ms; or an error
int tls_record(int tl_ms) {
    int tl_r = tls_read(tls_rec, 5, tl_ms);
    if (tl_r == 0)
        return 0;
    if (tl_r < 0)
        return TLS_CLOSED;
    int tl_len = (tls_rec[3] << 8) | tls_rec[4];
    if (tl_len > 16384 + 256)
        return TLS_TOO_BIG;
    if (tls_read(tls_rec + 5, tl_len, TLS_WAIT) != 1)
        return TLS_CLOSED;
    return 5 + tl_len;
}

// the end of a handshake that failed: TCP closed, the error back
int tls_fail(int tl_e) {
    tcp_close();
    return tl_e;
}

void tls_random_bytes(char *tl_p, int tl_n) {
    for (int tl_i = 0; tl_i < tl_n; tl_i++)
        tl_p[tl_i] = (int)(wifi_random() >> 8) & 0xFF;
}

int tls_connect(char *tl_ip, int tl_port, char *tl_host) {
    tls_up = 0;
    tls_alert = 0;
    tls_random_bytes(tls_priv, 32);
    tls_random_bytes(tls_random, 32);
    tls_random_bytes(tls_session, 32);
    int tl_n = tls_client_hello(tl_host);
    if (!tcp_connect(tl_ip, tl_port))
        return TLS_NO_TCP;
    if (tcp_send(tls_ch, tl_n) < 0)
        return tls_fail(TLS_SEND);
    // the ServerHello: a handshake record (an alert when the server does not want our offer)
    int tl_r = tls_record(TLS_WAIT);
    if (tl_r == 0)
        return tls_fail(TLS_TIMEOUT);
    if (tl_r < 0)
        return tls_fail(tl_r);
    if (tls_rec[0] == 21) {
        tls_alert = tls_rec[6];
        return tls_fail(TLS_ALERT);
    }
    if (tls_rec[0] != 22)
        return tls_fail(TLS_PROTOCOL);
    int tl_m = 4 + ((tls_rec[6] << 16) | (tls_rec[7] << 8) | tls_rec[8]);
    if (tl_m > tl_r - 5)
        return tls_fail(TLS_BAD_HELLO);
    int tl_e = tls_server_hello(tls_rec + 5, tl_m);
    if (tl_e != TLS_OK)
        return tls_fail(tl_e);
    tls_transcript_add(tls_rec + 5, tl_m);
    x25519(tls_shared, tls_priv, tls_server_pub);
    int tl_zero = 0;
    for (int tl_i = 0; tl_i < 32; tl_i++)
        tl_zero |= tls_shared[tl_i];
    if (tl_zero == 0)
        return tls_fail(TLS_BAD_HELLO);
    tls_handshake_keys();
    // the encrypted messages of the server, up to its Finished
    int tl_done = 0;
    while (tl_done == 0) {
        tl_r = tls_record(TLS_WAIT);
        if (tl_r == 0)
            return tls_fail(TLS_TIMEOUT);
        if (tl_r < 0)
            return tls_fail(tl_r);
        if (tls_rec[0] == 21) {
            tls_alert = tls_rec[6];
            return tls_fail(TLS_ALERT);
        }
        if (tls_rec[0] == 23) {
            tl_n = tls_open(tls_rec, tl_r);
            if (tl_n < 0)
                return tls_fail(TLS_BAD_RECORD);
            if (tls_type == 21) {
                tls_alert = tls_rec[6];
                return tls_fail(TLS_ALERT);
            }
            if (tls_type != 22)
                return tls_fail(TLS_PROTOCOL);
            tl_done = tls_handshake_in(tls_rec + 5, tl_n);
            if (tl_done < 0)
                return tls_fail(tl_done);
        } else if (tls_rec[0] != 20) {
            // (20: change_cipher_spec, sent for middleboxes: nothing to do)
            return tls_fail(TLS_PROTOCOL);
        }
    }
    // ours: change_cipher_spec, then the Finished (still with the handshake keys); then the application keys
    tls_out[0] = 20;
    tls_out[1] = 3;
    tls_out[2] = 3;
    tls_out[3] = 0;
    tls_out[4] = 1;
    tls_out[5] = 1;
    if (tcp_send(tls_out, 6) < 0)
        return tls_fail(TLS_SEND);
    tl_n = tls_client_finished(tls_out);
    if (tcp_send(tls_out, tl_n) < 0)
        return tls_fail(TLS_SEND);
    tls_up = 1;
    tls_rpos = 0;
    tls_rend = 0;
    return TLS_OK;
}

int tls_send(char *tl_data, int tl_n) {
    if (!tls_up)
        return -1;
    int tl_done = 0;
    while (tl_done < tl_n) {
        int tl_k = tl_n - tl_done;
        if (tl_k > TLS_CHUNK)
            tl_k = TLS_CHUNK;
        for (int tl_i = 0; tl_i < tl_k; tl_i++)
            tls_out[5 + tl_i] = tl_data[tl_done + tl_i];
        int tl_len = tls_seal(tls_out, tl_k, 23);
        if (tcp_send(tls_out, tl_len) < 0) {
            tls_up = 0;
            return -1;
        }
        tl_done += tl_k;
    }
    return tl_n;
}

int tls_recv(char *tl_buf, int tl_max, int tl_ms) {
    while (tls_rpos >= tls_rend) {
        if (!tls_up)
            return -1;
        int tl_r = tls_record(tl_ms);
        if (tl_r == 0)
            return 0;
        if (tl_r < 0 || tls_rec[0] == 21) {
            tls_up = 0;
            return -1;
        }
        if (tls_rec[0] == 23) {
            int tl_n = tls_open(tls_rec, tl_r);
            if (tl_n < 0) {
                tls_up = 0;
                return -1;
            }
            if (tls_type == 23) {
                tls_rpos = 5;
                tls_rend = 5 + tl_n;
            } else if (tls_type == 21) {
                // an alert: close_notify (0) at the end, or an error
                tls_alert = tls_rec[6];
                tls_up = 0;
                return -1;
            }
            // (22: a NewSessionTicket or the like: passed over)
        }
    }
    int tl_k = tls_rend - tls_rpos;
    if (tl_k > tl_max)
        tl_k = tl_max;
    for (int tl_i = 0; tl_i < tl_k; tl_i++)
        tl_buf[tl_i] = tls_rec[tls_rpos + tl_i];
    tls_rpos += tl_k;
    return tl_k;
}

void tls_close() {
    if (tls_up) {
        tls_out[5] = 1;  // an alert: warning, close_notify
        tls_out[6] = 0;
        int tl_r = tcp_send(tls_out, tls_seal(tls_out, 2, 21));
        tls_up = 0;
    }
    tcp_close();
}
