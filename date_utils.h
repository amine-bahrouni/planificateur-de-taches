#ifndef DATE_UTILS_H
#define DATE_UTILS_H

typedef struct {
    int day;
    int month;
    int year;
} Date;

typedef struct {
    int hour;
    int minute;
} Time;

/* Validation */
int isLeapYear(int year);
int daysInMonth(int month, int year);
int isValidDate(Date d);
int isValidTime(Time t);

/* Comparaisons (-1 si a < b, 0 si a == b, 1 si a > b) */
int compareDate(Date a, Date b);
int compareTime(Time a, Time b);
int compareDateTime(Date d1, Time t1, Date d2, Time t2);

/* Conversions pratiques pour les calculs d'intervalles */
int timeToMinutes(Time t);
Time minutesToTime(int totalMinutes);

/* Horloge temps reel */
void getCurrentDateTime(Date *d, Time *t);

/* Convertit une date en numero de jour absolu (jours depuis une epoque lointaine).
   Permet de comparer des instants a cheval sur plusieurs jours. */
long dateToSerial(Date d);

/* Utilitaires pour les periodes (semaine / mois) */
/* Calcule le jour julien / jour de la semaine (0 = Dimanche, 1 = Lundi, ...) */
int dayOfWeek(Date d);
Date addDays(Date d, int days);
int isSameDate(Date a, Date b);
int isDateInWeek(Date target, Date reference);
int isDateInMonth(Date target, Date reference);

#endif /* DATE_UTILS_H */
