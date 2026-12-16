// K&R B10: <time.h> without the clock: mktime, difftime, strftime and asctime of fixed dates in a struct tm
#include <stdio.h>
#include <time.h>
#include <string.h>

void setdate(struct tm *t, int year, int mon, int day, int hour, int min, int sec) {
    memset(t, 0, sizeof *t);
    t->tm_year = year - 1900;
    t->tm_mon = mon - 1;
    t->tm_mday = day;
    t->tm_hour = hour;
    t->tm_min = min;
    t->tm_sec = sec;
    t->tm_isdst = 0;
}

int main() {
    struct tm a, b, c;
    time_t ta, tb;
    char buf[100];
    clock_t c0;

    setdate(&a, 1988, 12, 25, 12, 0, 0);
    setdate(&b, 1989, 1, 1, 0, 0, 0);
    ta = mktime(&a);
    tb = mktime(&b);
    printf("mktime ok: %d\n", ta != (time_t) -1 && tb != (time_t) -1);
    printf("difftime: %.0f seconds = %.1f days\n", difftime(tb, ta), difftime(tb, ta) / 86400);
    printf("weekday %d, day of year %d\n", a.tm_wday, a.tm_yday);

    /* mktime normalizes fields out of range */
    setdate(&c, 1988, 12, 31 + 7, 25, 61, 0);
    mktime(&c);
    printf("normalized: %d-%02d-%02d %02d:%02d wday %d\n", c.tm_year + 1900, c.tm_mon + 1, c.tm_mday,
           c.tm_hour, c.tm_min, c.tm_wday);

    strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &a);
    printf("strftime: %s\n", buf);
    strftime(buf, sizeof buf, "%A %d %B %Y, %a %b, day %j, %I %p, %%", &a);
    printf("strftime: %s\n", buf);
    strftime(buf, sizeof buf, "%y/%m/%d", &b);
    printf("strftime: %s\n", buf);
    printf("asctime: %s", asctime(&a));
    printf("strftime too small: %d\n", (int) strftime(buf, 5, "%Y-%m-%d", &a));

    c0 = clock();
    printf("clock works: %d, CLOCKS_PER_SEC positive: %d\n", c0 != (clock_t) -1, CLOCKS_PER_SEC > 0);
    printf("time works: %d\n", time(NULL) > ta);
    return 0;
}
