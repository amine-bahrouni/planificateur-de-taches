#ifndef ACTIVITY_H
#define ACTIVITY_H

#include "date.h"

#define TITLE_LEN 100
#define DESC_LEN  256

enum { TYPE_TASK = 1, TYPE_APPOINTMENT };
enum { PRIORITY_LOW = 1, PRIORITY_MEDIUM, PRIORITY_HIGH };
enum { STATUS_PLANNED = 1, STATUS_IN_PROGRESS, STATUS_DONE, STATUS_CANCELLED };

typedef struct {
    int  id, type;
    char title[TITLE_LEN];
    char description[DESC_LEN];
    Date date;
    Time start;
    int  duration;              /* minutes (1 a 1440) */
    int  priority, status;
} Activity;

/* Tableau dynamique (capacite doublee par realloc). Initialiser avec {0}. */
typedef struct {
    Activity *items;
    int count, capacity, lastId;
} ActivityList;

int  addActivity(ActivityList *l, Activity a);   /* retourne l'ID, -1 si memoire insuffisante */
int  removeActivity(ActivityList *l, int id);
Activity *findActivity(ActivityList *l, int id);
void sortActivities(ActivityList *l);            /* ordre chronologique */
void freeList(ActivityList *l);

/* Regles metier */
int isDelayed(const Activity *a, Date d, Time t);
int hasConflict(const Activity *a, const Activity *b);
const Activity *findDuplicate(const ActivityList *l, const Activity *a);   /* meme titre, date et heure */

#endif
