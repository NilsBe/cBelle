// K&R 8.5: an implementation of fopen and getc of its own over open and read (struct _iobuf, flags, _fillbuf)
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>

#define MYEOF (-1)
#define MYBUFSIZ 16
#define MYOPEN_MAX 8

typedef struct myiobuf {
    int cnt;      /* characters left */
    char *ptr;    /* next character position */
    char *base;   /* location of the buffer */
    int flag;     /* mode of file access */
    int fd;       /* file descriptor */
} MYFILE;

enum myflags {
    MREAD = 01,
    MWRITE = 02,
    MUNBUF = 04,
    MEOF = 010,
    MERR = 020
};

MYFILE myiob[MYOPEN_MAX];

int myfillbuf(MYFILE *fp);

#define mygetc(p) (--(p)->cnt >= 0 ? (unsigned char) *(p)->ptr++ : myfillbuf(p))

/* myfopen: open a file, return a file pointer */
MYFILE *myfopen(char *name, char *mode) {
    int fd;
    MYFILE *fp;

    if (*mode != 'r' && *mode != 'w' && *mode != 'a')
        return NULL;
    for (fp = myiob; fp < myiob + MYOPEN_MAX; fp++)
        if ((fp->flag & (MREAD | MWRITE)) == 0)
            break;   /* found a free slot */
    if (fp >= myiob + MYOPEN_MAX)
        return NULL;
    if (*mode == 'w')
        fd = open(name, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    else if (*mode == 'a') {
        if ((fd = open(name, O_WRONLY, 0)) == -1)
            fd = open(name, O_WRONLY | O_CREAT, 0666);
        lseek(fd, 0L, 2);
    } else
        fd = open(name, O_RDONLY, 0);
    if (fd == -1)
        return NULL;
    fp->fd = fd;
    fp->cnt = 0;
    fp->base = NULL;
    fp->flag = (*mode == 'r') ? MREAD : MWRITE;
    return fp;
}

/* myfillbuf: allocate and fill the input buffer */
int myfillbuf(MYFILE *fp) {
    int bufsize;

    if ((fp->flag & (MREAD | MEOF | MERR)) != MREAD)
        return MYEOF;
    bufsize = (fp->flag & MUNBUF) ? 1 : MYBUFSIZ;
    if (fp->base == NULL)
        if ((fp->base = (char *) malloc(bufsize)) == NULL)
            return MYEOF;
    fp->ptr = fp->base;
    fp->cnt = read(fp->fd, fp->ptr, bufsize);
    if (--fp->cnt < 0) {
        if (fp->cnt == -1)
            fp->flag |= MEOF;
        else
            fp->flag |= MERR;
        fp->cnt = 0;
        return MYEOF;
    }
    return (unsigned char) *fp->ptr++;
}

int myfclose(MYFILE *fp) {
    free(fp->base);
    fp->base = NULL;
    fp->flag = 0;
    return close(fp->fd);
}

int main() {
    MYFILE *fp;
    int c, n = 0, lines = 0, fills = 0;

    printf("bad mode: %d\n", myfopen("kr_8_5_fopen.txt", "x") == NULL);
    printf("missing: %d\n", myfopen("kr_8_5_none.txt", "r") == NULL);
    fp = myfopen("kr_8_5_fopen.txt", "r");
    if (fp == NULL) {
        printf("can't open\n");
        return 0;
    }
    while ((c = mygetc(fp)) != MYEOF) {
        putchar(c);
        n++;
        if (c == '\n')
            lines++;
        if (fp->cnt == MYBUFSIZ - 1)
            fills++;
    }
    printf("%d characters, %d lines, %d full buffers, eof flag %d\n", n, lines, fills, (fp->flag & MEOF) != 0);
    printf("slot %d\n", (int) (fp - myiob));
    myfclose(fp);
    printf("slot free again: %d\n", myfopen("kr_8_5_fopen.txt", "r") == myiob);
    return 0;
}
