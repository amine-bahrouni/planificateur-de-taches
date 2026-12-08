#include "date_utils.h"
#include <stdio.h>
#include <time.h>

int isLeapYear(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int month, int year)
{
    static const int days[] = { 31, 28, 31, 30, 31, 30,
                                31, 31, 30, 31, 30, 31 };

    if (month < 1 || month > 12)
        return 0;
    if (month == 2 && isLeapYear(year))
        return 29;
    return days[month - 1];
}

int isValidDate(Date d)
{
    if (d.year < 1900 || d.year > 2100)
        return 0;
    if (d.month < 1 || d.month > 12)
        return 0;
    return d.day >= 1 && d.day <= daysInMonth(d.month, d.year);
}

int isValidTime(Time t)
{
    return t.hour >= 0 && t.hour <= 23 &&
           t.minute >= 0 && t.minute <= 59;
}

int compareDate(Date a, Date b)
{
    if (a.year != b.year)
        return (a.year < b.year) ? -1 : 1;
    if (a.month != b.month)
        return (a.month < b.month) ? -1 : 1;
    if (a.day != b.day)
        return (a.day < b.day) ? -1 : 1;
    return 0;
}

int compareTime(Time a, Time b)
{
    int minA = timeToMinutes(a);
    int minB = timeToMinutes(b);
    if (minA < minB) return -1;
    if (minA > minB) return 1;
    return 0;
}

int compareDateTime(Date d1, Time t1, Date d2, Time t2)
{
    int cmp = compareDate(d1, d2);
    if (cmp != 0)
        return cmp;
    return compareTime(t1, t2);
}

int timeToMinutes(Time t)
{
    return t.hour * 60 + t.minute;
}

Time minutesToTime(int totalMinutes)
{
    Time t;
    /* Normalisation sur 24h */
    totalMinutes = (totalMinutes % 1440 + 1440) % 1440;
    t.hour = totalMinutes / 60;
    t.minute = totalMinutes % 60;
    return t;
}

void getCurrentDateTime(Date *d, Time *t)
{
    time_t now = time(NULL);
    struct tm *local = localtime(&now);

    if (!local) {
        d->day = 1; d->month = 1; d->year = 1970;
        t->hour = 0; t->minute = 0;
        return;
    }

    d->day    = local->tm_mday;
    d->month  = local->tm_mon + 1;
    d->year   = local->tm_year + 1900;
    t->hour   = local->tm_hour;
    t->minute = local->tm_min;
}

/* Algorithme de Sakamoto pour le jour de la semaine (0 = Dimanche, 1 = Lundi, ... 6 = Samedi) */
int dayOfWeek(Date d)
{
    static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    int y = d.year;

    if (d.month < 1 || d.month > 12 || d.day < 1)
        return -1;

    if (d.month < 3)
        y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[d.month - 1] + d.day) % 7;
}

/* Algorithme days_from_civil de Howard Hinnant : nombre de jours depuis le 01/01/1970. */
long dateToSerial(Date d)
{
    long y = d.year;
    int  m = d.month;
    int  day = d.day;

    y -= (m <= 2);
    long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    int adjustedMonth = m + (m > 2 ? -3 : 9);
    unsigned doy = (unsigned)((153 * adjustedMonth + 2) / 5 + day - 1);
    unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;

    return era * 146097L + (long)doe - 719468L;
}

Date addDays(Date d, int days)
{
    struct tm tm_date = { 0 };
    tm_date.tm_mday = d.day + days;
    tm_date.tm_mon  = d.month - 1;
    tm_date.tm_year = d.year - 1900;
    tm_date.tm_hour = 12; /* midi : evite les surprises de changement d'heure */

    mktime(&tm_date);

    Date res;
    res.day   = tm_date.tm_mday;
    res.month = tm_date.tm_mon + 1;
    res.year  = tm_date.tm_year + 1900;
    return res;
}

int isSameDate(Date a, Date b)
{
    return compareDate(a, b) == 0;
}

/* Verifie si la date 'target' se situe dans la meme semaine (Lundi-Dimanche) que 'reference' */
int isDateInWeek(Date target, Date reference)
{
    if (!isValidDate(target) || !isValidDate(reference))
        return 0;

    /* On trouve le lundi de la semaine de reference */
    /* dayOfWeek donne 0=Dim, 1=Lun ... 6=Sam. En convention Lundi=1er jour : */
    int dow = dayOfWeek(reference);
    if (dow < 0)
        return 0;

    int offsetToMonday = (dow == 0) ? -6 : (1 - dow);
    Date monday = addDays(reference, offsetToMonday);
    Date sunday = addDays(monday, 6);

    return (compareDate(target, monday) >= 0 && compareDate(target, sunday) <= 0);
}

int isDateInMonth(Date target, Date reference)
{
    return target.year == reference.year && target.month == reference.month;
}
