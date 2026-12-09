#include "date.h"
#include <time.h>

int isLeapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int daysInMonth(int m, int y)
{
    static const int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m < 1 || m > 12) return 0;
    return (m == 2 && isLeapYear(y)) ? 29 : days[m - 1];
}

int isValidDate(Date d)
{
    return d.year >= 1900 && d.year <= 2100 &&
           d.day >= 1 && d.day <= daysInMonth(d.month, d.year);
}

int isValidTime(Time t) { return t.hour >= 0 && t.hour < 24 && t.minute >= 0 && t.minute < 60; }

/* Algorithme days_from_civil (Howard Hinnant) : jours depuis 1970 */
long dateToSerial(Date d)
{
    long y = d.year - (d.month <= 2);
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = y - era * 400;
    long doy = (153 * (d.month + (d.month > 2 ? -3 : 9)) + 2) / 5 + d.day - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

long toMinutes(Date d, Time t) { return dateToSerial(d) * 1440 + t.hour * 60 + t.minute; }

/* 01/01/1970 (serial 0) = jeudi : (serial + 3) % 7 -> 0 = lundi */
int dayOfWeek(Date d)
{
    return (int)((dateToSerial(d) + 3) % 7 + 7) % 7;
}

int isDateInWeek(Date target, Date ref)
{
    if (!isValidDate(target) || !isValidDate(ref)) return 0;
    long monday = dateToSerial(ref) - dayOfWeek(ref);
    long t = dateToSerial(target);
    return t >= monday && t <= monday + 6;
}

void getNow(Date *d, Time *t)
{
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    *d = (Date){ lt->tm_mday, lt->tm_mon + 1, lt->tm_year + 1900 };
    *t = (Time){ lt->tm_hour, lt->tm_min };
}
