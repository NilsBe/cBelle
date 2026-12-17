// The functions of the console of the ESP32-S3 for a program: #include "console.c" (-I cBelle\lib\esp32s3 -I
// cBelle\lib). console_core.c has them as con_print, con_millis ... (<stdio.h> takes that file alone), console_names.c
// gives them their short names: print, millis ...
#include "console_core.c"
#include "console_names.c"
#define rgb con_rgb  // (rgb.c has it on this board)
