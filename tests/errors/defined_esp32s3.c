// the names cbelle defines for esp32s3; one defined with #define
#pragma target esp32s3
#define OWN
#ifdef __xtensa__
#ifdef CBELLE_ESP32S3
#ifdef OWN
#ifndef CBELLE_ESP32
#ifndef __riscv
#ifndef __arm__
int x = y;
#endif
#endif
#endif
#endif
#endif
#endif
int main() {
    return 0;
}
// expect: (10): y is no constant (a constant stands above its use)
