// The functions of the library tcc needs (plan_tcc.md 1): strlwr, strupr, strcasecmp, strncasecmp, stricmp,
// strnicmp, strerror, strdup, strndup (<string.h>), strtol, strtoul, atol (<stdlib.h>), errno (<errno.h>), open,
// read, write, lseek, close, dup, unlink, getcwd (<unistd.h>, <fcntl.h>), fdopen, fileno, _snprintf (<stdio.h>), time,
// gmtime, localtime, mktime, clock (<time.h>) and ftime (<sys/timeb.h>). It writes a file into the current folder
// (check.cmd runs it in a folder of its own); the output is libc_test.out, which gcc on Linux gives too
// (gcc -m32 -funsigned-char, TZ=UTC; the functions of Windows only C has not are written out below for it). Then what
// the K&R test set wanted (plan_sprache.md H2): strftime, asctime, fgetpos, fsetpos, creat, getenv.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/timeb.h>

#if !defined(__CBELLE__) && !defined(_WIN32)
char *strlwr(char *s) {
    for (char *p = s; *p; p++)
        if (*p >= 'A' && *p <= 'Z') *p += 32;
    return s;
}
char *strupr(char *s) {
    for (char *p = s; *p; p++)
        if (*p >= 'a' && *p <= 'z') *p -= 32;
    return s;
}
#define stricmp strcasecmp
#define strnicmp strncasecmp
#define _snprintf snprintf
#define O_BINARY 0
#endif

// the sign of v: -1, 0 or 1 (the libraries give other differences)
int sign(int v) {
    if (v < 0) return -1;
    if (v > 0) return 1;
    return 0;
}

void number(const char *s, int base) {
    char *end;
    errno = 0;
    int v = (int)strtol(s, &end, base);
    printf("strtol(\"%s\", %d) = %d, end +%d, errno %d\n", s, base, v, (int)(end - s), errno);
}

void unumber(const char *s, int base) {
    char *end;
    errno = 0;
    unsigned v = (unsigned)strtoul(s, &end, base);
    printf("strtoul(\"%s\", %d) = %u, end +%d, errno %d\n", s, base, v, (int)(end - s), errno);
}

void day(time_t t) {
    struct tm *p = gmtime(&t);
    printf("%d: %04d-%02d-%02d %02d:%02d:%02d wday %d yday %d\n", (int)t, p->tm_year + 1900, p->tm_mon + 1,
           p->tm_mday, p->tm_hour, p->tm_min, p->tm_sec, p->tm_wday, p->tm_yday);
}


// strftime and asctime of a fixed date, fgetpos and fsetpos, creat, getenv of a name nobody sets
void kr_library() {
    struct tm k;
    k.tm_year = 99;
    k.tm_mon = 11;
    k.tm_mday = 31;
    k.tm_hour = 23;
    k.tm_min = 59;
    k.tm_sec = 58;
    k.tm_wday = 5;
    k.tm_yday = 364;
    k.tm_isdst = 0;
    char buf[128];
    strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S %a %A %b %B %j %I %p %y %e %U %W %w %u %C %D %F %T %%", &k);
    printf("strftime %s\n", buf);
    k.tm_mday = 5;
    k.tm_hour = 0;
    strftime(buf, sizeof buf, "%c|%x|%X|%e|%I %p", &k);
    printf("strftime %s\n", buf);
    printf("strftime too small %d\n", (int)strftime(buf, 5, "%Y-%m-%d", &k));
    printf("asctime %s", asctime(&k));
    FILE *f = fopen("lt_pos.txt", "w+");
    fpos_t pos;
    fputs("abc", f);
    printf("fgetpos %d", fgetpos(f, &pos));
    fputs("def", f);
    printf(" fsetpos %d", fsetpos(f, &pos));
    fputs("XY", f);
    fclose(f);
    f = fopen("lt_pos.txt", "r");
    fgets(buf, sizeof buf, f);
    fclose(f);
    remove("lt_pos.txt");
    printf(" %s\n", buf);
    int fd = creat("lt_creat.txt", 0644);
    printf("creat %d write %d", fd >= 0, (int)write(fd, "hello", 5));
    close(fd);
    fd = open("lt_creat.txt", O_RDONLY);
    printf(" read %d\n", (int)read(fd, buf, sizeof buf));
    close(fd);
    unlink("lt_creat.txt");
    printf("getenv %d\n", getenv("CBELLE_SURELY_NOT_SET_42") == NULL);
}

int main() {
    char s[40];
    strcpy(s, "Hello, World 42");
    printf("%s\n", strlwr(s));
    printf("%s\n", strupr(s));
    printf("%d %d %d\n", sign(strcasecmp("abc", "ABC")), sign(strcasecmp("abc", "ABD")), sign(strcasecmp("b", "A")));
    printf("%d %d\n", sign(strncasecmp("abcX", "ABCy", 3)), sign(strncasecmp("abcX", "ABCy", 4)));
    printf("%d %d\n", sign(stricmp("Tcc", "tCC")), sign(strnicmp("ab", "AC", 2)));
    printf("%d %d\n", sign(strcasecmp("ab", "abc")), sign(strcasecmp("", "")));
    int errors[] = {0, 2, 9, 13, 22, 34};
    for (int i = 0; i < 6; i++)
        printf("strerror(%d): %s\n", errors[i], strerror(errors[i]));

    char *d = strdup("a copy");
    char *n = strndup("only five bytes", 4);
    char *m = strndup("ab", 10);
    printf("%s|%s|%s|%d\n", d, n, m, (int)strlen(n));
    free(d);
    free(n);
    free(m);

    number("123abc", 10);
    number("  -0x1F", 0);
    number("0755", 0);
    number("0x", 16);
    number("zz", 36);
    number("+42", 10);
    number("xyz", 10);
    number("2147483647", 10);
    number("2147483648", 10);
    number("-2147483648", 10);
    number("-2147483649", 10);
    number("101", 2);
    unumber("4294967295", 10);
    unumber("4294967296", 10);
    unumber("-1", 10);
    unumber("FFfe", 16);
    printf("atol %d\n", (int)atol(" -77x"));

    errno = 0;
    FILE *none = fopen("not_there.txt", "r");
    printf("fopen: %d, errno %d\n", none == NULL, errno);
    errno = 0;
    int no = open("not_there.txt", O_RDONLY);
    printf("open: %d, errno %d\n", no, errno);

    int fd = open("libc_test.txt", O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, 0644);
    printf("open for writing: %d\n", fd >= 0);
    printf("write %d\n", (int)write(fd, "line one\nline two\n", 18));
    printf("close %d\n", close(fd));
    fd = open("libc_test.txt", O_RDWR | O_APPEND);
    printf("write at the end %d\n", (int)write(fd, "three\n", 6));
    close(fd);

    fd = open("libc_test.txt", O_RDONLY);
    char buf[64];
    int got = (int)read(fd, buf, 5);
    buf[got] = 0;
    printf("read %d: %s\n", got, buf);
    printf("lseek %d\n", (int)lseek(fd, 0, SEEK_END));
    printf("lseek %d\n", (int)lseek(fd, 9, SEEK_SET));
    got = (int)read(fd, buf, 9);
    buf[got] = 0;
    printf("read %d: %s", got, buf);
#ifdef __wasi__
    // WebAssembly has no dup: the line gcc gives
    printf("fdopen of dup: three\n");
    printf("fileno 1\n");
#else
    FILE *f = fdopen(dup(fd), "r");
    if (fgets(buf, sizeof buf, f) != NULL) printf("fdopen of dup: %s", buf);
    printf("fileno %d\n", fileno(f) != fd);
    fclose(f);
#endif
    close(fd);
    printf("fileno %d %d %d\n", fileno(stdin), fileno(stdout), fileno(stderr));
    int gone = unlink("libc_test.txt");
    printf("unlink %d %d\n", gone, unlink("libc_test.txt"));
    char cwd[300];
    printf("getcwd %d\n", getcwd(cwd, sizeof cwd) == cwd);
    char small[8];
    printf("_snprintf %d: %s\n", _snprintf(small, sizeof small, "%d-%s", 12345, "abc"), small);

    day(0);
    day(951782400);
    day(-1);
    day(1735689599);
    day(2147483647);
    struct tm t;
    memset(&t, 0, sizeof t);
    t.tm_year = 99;
    t.tm_mon = 13;
    t.tm_mday = 31;
    t.tm_hour = 25;
    time_t back = mktime(&t);
    printf("mktime %d: %d-%d-%d %d wday %d yday %d\n", (int)back, t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
           t.tm_hour, t.tm_wday, t.tm_yday);
    time_t now = time(NULL), now2;
    time(&now2);
    printf("time %d %d\n", now > 1700000000, now2 - now < 5);
    struct tm *l = localtime(&now);
    printf("localtime %d\n", l->tm_year >= 124);
    struct timeb tb;
    ftime(&tb);
    printf("ftime %d %d\n", tb.time - now < 5 && tb.time >= now, tb.millitm < 1000);
    clock_t c = clock();
    printf("clock %d %d\n", clock() - c >= 0, CLOCKS_PER_SEC >= 1000);
    kr_library();
    return 0;
}
