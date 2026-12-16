// K&R 8.4: random access with lseek: get n bytes from any position of a file
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

/* get: read n bytes from position pos */
int get(int fd, long pos, char *buf, int n) {
    if (lseek(fd, pos, 0) >= 0)   /* get to pos */
        return read(fd, buf, n);
    else
        return -1;
}

int main() {
    char buf[32];
    int fd, n, i;
    long size;
    long where[] = { 0, 10, 26, 30, 100 };

    fd = open("kr_8_4_lseek.txt", O_RDONLY, 0);
    if (fd == -1) {
        printf("can't open\n");
        return 0;
    }
    size = lseek(fd, 0L, 2);
    printf("size %ld\n", size);
    for (i = 0; i < 5; i++) {
        n = get(fd, where[i], buf, 6);
        if (n < 0)
            n = 0;
        buf[n] = '\0';
        printf("at %3ld: %d bytes [%s]\n", where[i], n, buf);
    }
    /* relative moves */
    lseek(fd, 5L, SEEK_SET);
    lseek(fd, 3L, SEEK_CUR);
    n = read(fd, buf, 4);
    buf[n] = '\0';
    printf("5+3: [%s] now at %ld\n", buf, (long) lseek(fd, 0L, SEEK_CUR));
    lseek(fd, -4L, SEEK_END);
    n = read(fd, buf, 10);
    buf[n] = '\0';
    printf("last %d: [%s]\n", n, buf);
    close(fd);
    return 0;
}
