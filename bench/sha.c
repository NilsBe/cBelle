// 32-bit arithmetic: the SHA-256 of 8 MB with lib/sha256.c (rotations, additions, the message schedule)
int printf(char *format, ...);

#include "sha256.c"

enum { CHUNK = 65536, CHUNKS = 128 };

char chunk[65536];
char digest[32];

int main() {
    for (int i = 0; i < CHUNK; i++)
        chunk[i] = i % 251;
    sha256_start(0);
    for (int c = 0; c < CHUNKS; c++)
        sha256_add(0, chunk, CHUNK);
    sha256_end(0, digest);
    printf("sha256 of 8 MB: ");
    for (int i = 0; i < 8; i++)
        printf("%02x", digest[i]);
    printf("...\n");
    return 0;
}
