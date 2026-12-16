// K&R 5.7: multi-dimensional arrays, day of the year from a static char daytab[2][13] and back
#include <stdio.h>

static char daytab[2][13] = {
    {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31},
    {0, 31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}
};

int day_of_year(int year, int month, int day) {
    int i, leap;
    leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    for (i = 1; i < month; i++)
        day += daytab[leap][i];
    return day;
}

void month_day(int year, int yearday, int *pmonth, int *pday) {
    int i, leap;
    leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    for (i = 1; yearday > daytab[leap][i]; i++)
        yearday -= daytab[leap][i];
    *pmonth = i;
    *pday = yearday;
}

int total(char row[13]) {
    int i, t = 0;
    for (i = 1; i <= 12; i++)
        t += row[i];
    return t;
}

int count(char tab[][13], int n) {
    int i, t = 0;
    for (i = 0; i < n; i++)
        t += total(tab[i]);
    return t;
}

int main() {
    int m, d;
    printf("%d\n", day_of_year(1988, 3, 1));
    printf("%d\n", day_of_year(1900, 3, 1));
    printf("%d\n", day_of_year(2000, 12, 31));
    printf("%d\n", day_of_year(2023, 12, 31));
    month_day(1988, 60, &m, &d);
    printf("%d/%d\n", m, d);
    month_day(2023, 365, &m, &d);
    printf("%d/%d\n", m, d);
    month_day(2024, 100, &m, &d);
    printf("%d/%d\n", m, d);
    printf("%d %d %d\n", total(daytab[0]), total(daytab[1]), count(daytab, 2));
    printf("%d\n", (int)(sizeof daytab / sizeof daytab[0]));
    return 0;
}
