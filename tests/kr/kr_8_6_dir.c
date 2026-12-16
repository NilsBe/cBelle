// K&R 8.6: list a directory: opendir, readdir, closedir and stat (as fsize); only the files of this test, sorted
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>

#define MAXNAMES 20

int cmpname(const void *a, const void *b) {
    return strcmp(*(char **) a, *(char **) b);
}

/* fsize: the size of a file in bytes, -1 if it can't be accessed */
long fsize(char *name) {
    struct stat stbuf;

    if (stat(name, &stbuf) == -1)
        return -1;
    if ((stbuf.st_mode & S_IFMT) == S_IFDIR)
        return -2;
    return (long) stbuf.st_size;
}

int main() {
    DIR *dfd;
    struct dirent *dp;
    char *names[MAXNAMES];
    int n = 0, i, len;

    if ((dfd = opendir(".")) == NULL) {
        printf("can't open the folder\n");
        return 0;
    }
    while ((dp = readdir(dfd)) != NULL) {
        if (strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0)
            continue;   /* skip self and parent */
        len = strlen(dp->d_name);
        if (strncmp(dp->d_name, "kr_8_6_", 7) == 0 && len > 4 && strcmp(dp->d_name + len - 4, ".txt") == 0
            && n < MAXNAMES) {
            names[n] = (char *) malloc(len + 1);
            strcpy(names[n], dp->d_name);
            n++;
        }
    }
    closedir(dfd);
    qsort(names, n, sizeof(char *), cmpname);
    for (i = 0; i < n; i++) {
        printf("%8ld %s\n", fsize(names[i]), names[i]);
        free(names[i]);
    }
    printf("%d files\n", n);
    printf("missing: %ld, folder: %ld\n", fsize("kr_8_6_none.txt"), fsize("."));
    return 0;
}
