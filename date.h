#ifndef DATE_H
#define DATE_H

typedef struct { int day, month, year; } Date;
typedef struct { int hour, minute; } Time;

int  isLeapYear(int year);
int  daysInMonth(int month, int year);
int  isValidDate(Date d);                    /* 01/01/1900 a 31/12/2100 */
int  isValidTime(Time t);
long dateToSerial(Date d);                   /* jours depuis le 01/01/1970 */
long toMinutes(Date d, Time t);              /* minutes absolues */
int  dayOfWeek(Date d);                      /* 0 = lundi ... 6 = dimanche */
int  isDateInWeek(Date target, Date ref);    /* meme semaine lundi -> dimanche */
void getNow(Date *d, Time *t);

#endif
