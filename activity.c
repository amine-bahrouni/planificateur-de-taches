#include "activity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ActivityList *createActivityList(int initialCapacity)
{
    if (initialCapacity <= 0)
        initialCapacity = 16;

    ActivityList *list = (ActivityList *)malloc(sizeof(ActivityList));
    if (!list) return NULL;

    list->items = (Activity *)malloc(sizeof(Activity) * (size_t)initialCapacity);
    if (!list->items) {
        free(list);
        return NULL;
    }

    list->count = 0;
    list->capacity = initialCapacity;
    list->nextId = 1;
    return list;
}

void freeActivityList(ActivityList *list)
{
    if (list) {
        if (list->items) {
            free(list->items);
        }
        free(list);
    }
}

int addActivity(ActivityList *list, Activity act)
{
    if (!list) return -1;

    if (list->count >= list->capacity) {
        int newCap = list->capacity * 2;
        Activity *newItems = (Activity *)realloc(list->items, sizeof(Activity) * (size_t)newCap);
        if (!newItems) return -1;
        list->items = newItems;
        list->capacity = newCap;
    }

    /* Un identifiant deja present est remplace par un nouvel identifiant libre. */
    if (act.id > 0 && findActivityById(list, act.id) != NULL) {
        act.id = 0;
    }

    if (act.id <= 0) {
        act.id = list->nextId++;
    } else {
        if (act.id >= list->nextId) {
            list->nextId = act.id + 1;
        }
    }

    list->items[list->count++] = act;
    return act.id;
}

int removeActivity(ActivityList *list, int id)
{
    if (!list) return 0;
    int idx = -1;
    for (int i = 0; i < list->count; i++) {
        if (list->items[i].id == id) {
            idx = i;
            break;
        }
    }
    if (idx == -1) return 0;

    /* Décalage vers la gauche */
    for (int i = idx; i < list->count - 1; i++) {
        list->items[i] = list->items[i + 1];
    }
    list->count--;
    return 1;
}

Activity *findActivityById(ActivityList *list, int id)
{
    if (!list) return NULL;
    for (int i = 0; i < list->count; i++) {
        if (list->items[i].id == id) {
            return &list->items[i];
        }
    }
    return NULL;
}

const char *activityTypeToString(ActivityType type)
{
    switch (type) {
    case TYPE_TASK:        return "Tache";
    case TYPE_APPOINTMENT: return "Rendez-vous";
    default:               return "Inconnu";
    }
}

const char *priorityToString(Priority p)
{
    switch (p) {
    case PRIORITY_LOW:    return "Basse";
    case PRIORITY_MEDIUM: return "Moyenne";
    case PRIORITY_HIGH:   return "Haute";
    default:              return "Inconnue";
    }
}

const char *statusToString(Status s)
{
    switch (s) {
    case STATUS_PLANNED:     return "Planifiee";
    case STATUS_IN_PROGRESS: return "En cours";
    case STATUS_DONE:        return "Terminee";
    case STATUS_CANCELLED:   return "Annulee";
    default:                 return "Inconnu";
    }
}

Time getEndTime(Time start, int durationMinutes)
{
    int startMin = timeToMinutes(start);
    return minutesToTime(startMin + durationMinutes);
}

/* Instant de debut exprime en minutes absolues depuis une date de reference lointaine.
   Permet de gerer correctement les activites qui passent minuit. */
static long absoluteStartMinutes(const Activity *act)
{
    return dateToSerial(act->date) * 1440L + timeToMinutes(act->start);
}

int isActivityDelayed(const Activity *act, Date nowDate, Time nowTime)
{
    if (!act) return 0;
    /* Une activité terminée ou annulée ne peut pas être en retard */
    if (act->status == STATUS_DONE || act->status == STATUS_CANCELLED) {
        return 0;
    }

    long activityEnd = absoluteStartMinutes(act) + act->duration;
    long nowAbsolute = dateToSerial(nowDate) * 1440L + timeToMinutes(nowTime);

    /* Si l'échéance est antérieure à maintenant -> en retard */
    return activityEnd < nowAbsolute;
}

/*
 * Conflit de planification :
 * Deux activités non annulées dont les plages horaires se chevauchent.
 * Chevauchement strict : startA < endB ET startB < endA
 * (deux activités consécutives où une finit à 10:00 et l'autre commence à 10:00 ne sont PAS en conflit)
 * Le calcul en minutes absolues gere aussi les activites a cheval sur minuit.
 */
int checkConflict(const Activity *a, const Activity *b)
{
    if (!a || !b) return 0;
    if (a->id == b->id) return 0;
    if (a->status == STATUS_CANCELLED || b->status == STATUS_CANCELLED) return 0;

    long startA = absoluteStartMinutes(a);
    long endA   = startA + a->duration;

    long startB = absoluteStartMinutes(b);
    long endB   = startB + b->duration;

    return (startA < endB && startB < endA);
}

static int compareActivitiesChronological(const void *p1, const void *p2)
{
    const Activity *a = (const Activity *)p1;
    const Activity *b = (const Activity *)p2;

    int cmp = compareDate(a->date, b->date);
    if (cmp != 0) return cmp;
    return compareTime(a->start, b->start);
}

void sortActivitiesChronological(ActivityList *list)
{
    if (!list || list->count <= 1) return;
    qsort(list->items, (size_t)list->count, sizeof(Activity), compareActivitiesChronological);
}
