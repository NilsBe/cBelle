// The functions of <time.h> and <sys/timeb.h> (lib/include/time.h, sys/timeb.h) in cBelle: time, gmtime, localtime,
// mktime, clock, ftime, strftime, asctime, ctime and difftime. A time_t is an int, the seconds since 1970-01-01 00:00 UTC (up to the year 2038); the clock
// of the day comes from con_wall of console.c where it has one (CON_WALL: the PC and WebAssembly), on the boards time
// gives -1. cBelle knows no time zone: localtime is gmtime, the time in UTC. The names of the globals, parameters and
// locals begin with ti_: in cBelle a local may not have the name of a global of the program that includes this file.

typedef int time_t;
typedef int clock_t;

struct tm {
    int tm_sec;     // 0 to 59
    int tm_min;     // 0 to 59
    int tm_hour;    // 0 to 23
    int tm_mday;    // 1 to 31
    int tm_mon;     // 0 to 11
    int tm_year;    // the years since 1900
    int tm_wday;    // 0 (Sunday) to 6
    int tm_yday;    // 0 to 365
    int tm_isdst;   // 0: no summer time
};

struct timeb {
    time_t time;            // the seconds since 1970
    unsigned short millitm; // the milliseconds behind them
    short timezone;         // the minutes west of UTC: 0
    short dstflag;          // 0
};

struct tm ti_tm;    // the struct gmtime and localtime give

// the seconds since 1970-01-01 00:00 UTC, also into *ti_t if it is not NULL; -1 without a clock of the day
time_t time(time_t *ti_t) {
    int ti_s = -1;
#ifdef CON_WALL
    int ti_ms = 0;
    ti_s = con_wall(&ti_ms);
#endif
    if (ti_t != 0) *ti_t = ti_s;
    return ti_s;
}

// the time now into *ti_b: seconds and milliseconds, the zone UTC; 0, -1 without a clock of the day
int ftime(struct timeb *ti_b) {
    int ti_ms = 0, ti_s = -1;
#ifdef CON_WALL
    ti_s = con_wall(&ti_ms);
#endif
    ti_b->time = ti_s;
    ti_b->millitm = ti_ms;
    ti_b->timezone = 0;
    ti_b->dstflag = 0;
    if (ti_s == -1) return -1;
    return 0;
}

// the milliseconds the clock of console.c (millis) counts: only the difference of two says something
clock_t clock() {
    return con_millis();
}

// the days from 1970-01-01 to the day ti_d of the month ti_m (1 to 12) of the year ti_y (the calendar of today)
int ti_days(int ti_y, int ti_m, int ti_d) {
    if (ti_m <= 2) ti_y--;
    int ti_era = ti_y / 400;
    if (ti_y < 0 && ti_y % 400 != 0) ti_era--;
    int ti_yoe = ti_y - ti_era * 400;
    int ti_mp = (ti_m + 9) % 12;
    int ti_doy = (153 * ti_mp + 2) / 5 + ti_d - 1;
    int ti_doe = ti_yoe * 365 + ti_yoe / 4 - ti_yoe / 100 + ti_doy;
    return ti_era * 146097 + ti_doe - 719468;
}

// the time *ti_t in UTC as a struct tm (the same one at each call)
struct tm *gmtime(const time_t *ti_t) {
    int ti_s = *ti_t, ti_z = ti_s / 86400, ti_r = ti_s % 86400;
    if (ti_r < 0) {
        ti_r = ti_r + 86400;
        ti_z--;
    }
    ti_tm.tm_hour = ti_r / 3600;
    ti_tm.tm_min = ti_r / 60 % 60;
    ti_tm.tm_sec = ti_r % 60;
    ti_tm.tm_wday = (ti_z % 7 + 11) % 7;
    // the day ti_z after 1970-01-01 as year, month, day (Howard Hinnant's civil_from_days)
    ti_z = ti_z + 719468;
    int ti_era = ti_z / 146097;
    if (ti_z < 0 && ti_z % 146097 != 0) ti_era--;
    int ti_doe = ti_z - ti_era * 146097;
    int ti_yoe = (ti_doe - ti_doe / 1460 + ti_doe / 36524 - ti_doe / 146096) / 365;
    int ti_y = ti_yoe + ti_era * 400;
    int ti_doy = ti_doe - (365 * ti_yoe + ti_yoe / 4 - ti_yoe / 100);
    int ti_mp = (5 * ti_doy + 2) / 153;
    int ti_d = ti_doy - (153 * ti_mp + 2) / 5 + 1;
    int ti_m = ti_mp + 3;
    if (ti_mp >= 10) ti_m = ti_mp - 9;
    if (ti_m <= 2) ti_y++;
    ti_tm.tm_year = ti_y - 1900;
    ti_tm.tm_mon = ti_m - 1;
    ti_tm.tm_mday = ti_d;
    ti_tm.tm_yday = ti_days(ti_y, ti_m, ti_d) - ti_days(ti_y, 1, 1);
    ti_tm.tm_isdst = 0;
    return &ti_tm;
}

// the time *ti_t as a struct tm: cBelle knows no time zone, it is the one of gmtime (UTC)
struct tm *localtime(const time_t *ti_t) {
    return gmtime(ti_t);
}

// the seconds since 1970 for *ti_p in UTC, its fields brought into their ranges (tm_mon 12 is January of the next
// year ...) and tm_wday and tm_yday set
time_t mktime(struct tm *ti_p) {
    int ti_y = ti_p->tm_year + 1900 + ti_p->tm_mon / 12, ti_m = ti_p->tm_mon % 12;
    if (ti_m < 0) {
        ti_m = ti_m + 12;
        ti_y--;
    }
    int ti_t = (ti_days(ti_y, ti_m + 1, 1) + ti_p->tm_mday - 1) * 86400 + ti_p->tm_hour * 3600 + ti_p->tm_min * 60
               + ti_p->tm_sec;
    *ti_p = *gmtime(&ti_t);
    return ti_t;
}

#if defined(__x86_64__) || defined(__aarch64__) || defined(__i386__) || defined(__wasm__)
// the seconds from ti_a to ti_b (the targets with double)
double difftime(time_t ti_b, time_t ti_a) {
    return (double)ti_b - (double)ti_a;
}
#endif

// the name of day ti_n (0 Sunday) or, ti_month 1, of month ti_n (0 January)
const char *ti_name(int ti_n, int ti_month) {
    static const char *ti_days[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static const char *ti_months[] = {"January", "February", "March", "April", "May", "June", "July", "August",
                                      "September", "October", "November", "December"};
    if (ti_month) return ti_months[ti_n % 12];
    return ti_days[ti_n % 7];
}

// what strftime writes into: ti_room bytes free at ti_out (its 0 too), ti_len written; ti_room 0: it did not fit (no
// globals: a program without strftime keeps its bytes)
struct ti_writer {
    char *ti_out;
    int ti_len;
    int ti_room;
};

void ti_put(struct ti_writer *ti_w, int ti_c) {
    if (ti_w->ti_len + 1 < ti_w->ti_room) ti_w->ti_out[ti_w->ti_len] = ti_c;
    else ti_w->ti_room = 0;
    ti_w->ti_len++;
}

void ti_text(struct ti_writer *ti_w, const char *ti_s, int ti_n) {
    for (int ti_i = 0; ti_s[ti_i] != 0 && (ti_n < 0 || ti_i < ti_n); ti_i++) ti_put(ti_w, ti_s[ti_i]);
}

// ti_v with at least ti_width digits, zeros in front (ti_pad '0') or blanks (' ')
void ti_number(struct ti_writer *ti_w, int ti_v, int ti_width, int ti_pad) {
    char ti_d[12];
    int ti_n = 0;
    if (ti_v < 0) {
        ti_put(ti_w, '-');
        ti_v = -ti_v;
    }
    do {
        ti_d[ti_n++] = '0' + ti_v % 10;
        ti_v /= 10;
    } while (ti_v > 0);
    while (ti_n < ti_width) {
        ti_put(ti_w, ti_pad);
        ti_width--;
    }
    while (ti_n > 0) ti_put(ti_w, ti_d[--ti_n]);
}

void ti_format(struct ti_writer *ti_w, const char *ti_f, const struct tm *ti_p);

// one conversion %ti_c of strftime, as glibc writes it in the C locale
void ti_conversion(struct ti_writer *ti_w, int ti_c, const struct tm *ti_p) {
    int ti_h12 = ti_p->tm_hour % 12;
    if (ti_h12 == 0) ti_h12 = 12;
    if (ti_c == 'a') ti_text(ti_w, ti_name(ti_p->tm_wday, 0), 3);
    else if (ti_c == 'A') ti_text(ti_w, ti_name(ti_p->tm_wday, 0), -1);
    else if (ti_c == 'b' || ti_c == 'h') ti_text(ti_w, ti_name(ti_p->tm_mon, 1), 3);
    else if (ti_c == 'B') ti_text(ti_w, ti_name(ti_p->tm_mon, 1), -1);
    else if (ti_c == 'c') ti_format(ti_w, "%a %b %e %H:%M:%S %Y", ti_p);
    else if (ti_c == 'C') ti_number(ti_w, (ti_p->tm_year + 1900) / 100, 2, '0');
    else if (ti_c == 'd') ti_number(ti_w, ti_p->tm_mday, 2, '0');
    else if (ti_c == 'D' || ti_c == 'x') ti_format(ti_w, "%m/%d/%y", ti_p);
    else if (ti_c == 'e') ti_number(ti_w, ti_p->tm_mday, 2, ' ');
    else if (ti_c == 'F') ti_format(ti_w, "%Y-%m-%d", ti_p);
    else if (ti_c == 'H') ti_number(ti_w, ti_p->tm_hour, 2, '0');
    else if (ti_c == 'I') ti_number(ti_w, ti_h12, 2, '0');
    else if (ti_c == 'j') ti_number(ti_w, ti_p->tm_yday + 1, 3, '0');
    else if (ti_c == 'm') ti_number(ti_w, ti_p->tm_mon + 1, 2, '0');
    else if (ti_c == 'M') ti_number(ti_w, ti_p->tm_min, 2, '0');
    else if (ti_c == 'n') ti_put(ti_w, '\n');
    else if (ti_c == 'p') ti_text(ti_w, ti_p->tm_hour < 12 ? "AM" : "PM", -1);
    else if (ti_c == 'R') ti_format(ti_w, "%H:%M", ti_p);
    else if (ti_c == 'S') ti_number(ti_w, ti_p->tm_sec, 2, '0');
    else if (ti_c == 't') ti_put(ti_w, '\t');
    else if (ti_c == 'T' || ti_c == 'X') ti_format(ti_w, "%H:%M:%S", ti_p);
    else if (ti_c == 'u') ti_number(ti_w, ti_p->tm_wday == 0 ? 7 : ti_p->tm_wday, 1, '0');
    else if (ti_c == 'U') ti_number(ti_w, (ti_p->tm_yday + 7 - ti_p->tm_wday) / 7, 2, '0');
    else if (ti_c == 'w') ti_number(ti_w, ti_p->tm_wday, 1, '0');
    else if (ti_c == 'W') ti_number(ti_w, (ti_p->tm_yday + 7 - (ti_p->tm_wday + 6) % 7) / 7, 2, '0');
    else if (ti_c == 'y') ti_number(ti_w, (ti_p->tm_year + 1900) % 100, 2, '0');
    else if (ti_c == 'Y') ti_number(ti_w, ti_p->tm_year + 1900, 1, '0');
    else if (ti_c == 'z') ti_text(ti_w, "+0000", -1);
    else if (ti_c == 'Z') ti_text(ti_w, "GMT", -1);
    else if (ti_c == '%') ti_put(ti_w, '%');
    else {
        ti_put(ti_w, '%');
        ti_put(ti_w, ti_c);
    }
}

void ti_format(struct ti_writer *ti_w, const char *ti_f, const struct tm *ti_p) {
    while (*ti_f != 0) {
        if (*ti_f == '%' && ti_f[1] != 0) {
            ti_conversion(ti_w, ti_f[1], ti_p);
            ti_f += 2;
        } else {
            ti_put(ti_w, *ti_f);
            ti_f++;
        }
    }
}

// The time *ti_p as format ti_f says (the conversions of C and of POSIX: %a %A %b %B %c %C %d %D %e %F %H %I %j %m %M
// %p %R %S %T %u %U %w %W %x %X %y %Y %z %Z %%, as in the C locale; %Z is GMT, the zone of cBelle) into ti_s, at most
// ti_max bytes with the 0 behind them: the bytes without the 0, 0 if they do not fit
unsigned strftime(char *ti_s, unsigned ti_max, const char *ti_f, const struct tm *ti_p) {
    struct ti_writer ti_w;
    ti_w.ti_out = ti_s;
    ti_w.ti_len = 0;
    ti_w.ti_room = (int)ti_max;
    ti_format(&ti_w, ti_f, ti_p);
    if (ti_w.ti_room == 0) return 0;
    ti_s[ti_w.ti_len] = 0;
    return (unsigned)ti_w.ti_len;
}

// the time *ti_p as "Sun Sep 16 01:03:52 1973\n" (in a buffer of its own, the next call writes it again)
char *asctime(const struct tm *ti_p) {
    static char ti_ascii[32];
    strftime(ti_ascii, 32, "%a %b %e %H:%M:%S %Y\n", ti_p);
    return ti_ascii;
}

// asctime of localtime (UTC in cBelle)
char *ctime(const time_t *ti_t) {
    return asctime(localtime(ti_t));
}
