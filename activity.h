#ifndef ACTIVITY_H
#define ACTIVITY_H

#include "date_utils.h"

#define TITLE_LEN 100
#define DESC_LEN  256

typedef enum {
    TYPE_TASK = 1,
    TYPE_APPOINTMENT = 2
} ActivityType;

typedef enum {
    PRIORITY_LOW = 1,
    PRIORITY_MEDIUM = 2,
    PRIORITY_HIGH = 3
} Priority;

typedef enum {
    STATUS_PLANNED = 1,
    STATUS_IN_PROGRESS = 2,
    STATUS_DONE = 3,
    STATUS_CANCELLED = 4
} Status;

typedef struct {
    int          id;
    ActivityType type;
    char         title[TITLE_LEN];
    char         description[DESC_LEN];
    Date         date;
    Time         start;
    int          duration;      /* duree en minutes */
    Priority     priority;
    Status       status;
} Activity;

/* Tableau dynamique (realloc automatique) */
typedef struct {
    Activity *items;
    int       count;
    int       capacity;
    int       nextId;
} ActivityList;

/* Gestion de la memoire de la liste */
ActivityList *createActivityList(int initialCapacity);
void freeActivityList(ActivityList *list);
int addActivity(ActivityList *list, Activity act);
int removeActivity(ActivityList *list, int id);
Activity *findActivityById(ActivityList *list, int id);

/* Conversions chaînes pour l'affichage */
const char *activityTypeToString(ActivityType type);
const char *priorityToString(Priority p);
const char *statusToString(Status s);

/* Calcul heure de fin */
Time getEndTime(Time start, int durationMinutes);

/* Verifications metier */
int isActivityDelayed(const Activity *act, Date nowDate, Time nowTime);
int checkConflict(const Activity *a, const Activity *b);

/* Tri chronologique */
void sortActivitiesChronological(ActivityList *list);

#endif /* ACTIVITY_H */
