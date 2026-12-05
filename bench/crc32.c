// bits: the CRC-32 of 2 MB, bit by bit (shifts, xor, branches)
int printf(char *format, ...);

enum { SIZE = 2097152 };

char data[2097152];

int main() {
    unsigned x = 1;
    for (int i = 0; i < SIZE; i++) {
        x = x * 1103515245u + 12345u;
        data[i] = (int)(x >> 24);
    }
    unsigned crc = 0xFFFFFFFF;
    for (int i = 0; i < SIZE; i++) {
        crc = crc ^ (unsigned)data[i];
        for (int k = 0; k < 8; k++) {
            if ((crc & 1u) != 0u)
                crc = (crc >> 1) ^ 0xEDB88320;
            else
                crc = crc >> 1;
        }
    }
    printf("crc32 = %08x\n", ~crc);
    return 0;
}
