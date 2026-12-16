// <fcntl.h> of cBelle: open, creat and the flags (unistd.c, through <unistd.h>), the numbers of Linux; O_BINARY and O_TEXT
// of Windows make no difference (cBelle has no text mode). A header of cBelle is read once.
#include <unistd.h>

#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_ACCMODE 3
#define O_CREAT 0x40
#define O_EXCL 0x80
#define O_TRUNC 0x200
#define O_APPEND 0x400
#define O_BINARY 0
#define O_TEXT 0
#define creat un_creat
