#include "activity.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

int addActivity(ActivityList *l, Activity a)
{
    if (l->count == l->capacity) {
        int cap = l->capacity ? l->capacity * 2 : 16;
        Activity *p = realloc(l->items, sizeof(Activity) * (size_t)cap);
        if (!p) return -1;
        l->items = p;
        l->capacity = cap;
    }
    if (a.id <= 0 || findActivity(l, a.id)) a.id = l->lastId + 1;   /* ID libre, jamais reutilise */
    if (a.id > l->lastId) l->lastId = a.id;
    l->items[l->count++] = a;
    return a.id;
}

int removeActivity(ActivityList *l, int id)
{
    Activity *a = findActivity(l, id);
    if (!a) return 0;
    int i = (int)(a - l->items);
    for (int k = i; k < l->count - 1; k++)
        l->items[k] = l->items[k + 1];    
    l->count--;
    return 1;
}

Activity *findActivity(ActivityList *l, int id)
{
    for (int i = 0; i < l->count; i++)
        if (l->items[i].id == id) return &l->items[i];
    return NULL;
}

static long startKey(const Activity *a) {
    return toMinutes(a->date, a->start);
}

void sortActivities(ActivityList *l) {
    for (int i = 1; i < l->count; i++) {
        Activity cur = l->items[i];          // copie de l'element a inserer
        long key = startKey(&cur);
        int j = i - 1;
        while (j >= 0 && startKey(&l->items[j]) > key) {
            l->items[j + 1] = l->items[j];   // decale les elements plus grands vers la droite
            j--;
        }
        l->items[j + 1] = cur;               // place l'element dans le trou
    }
}

void freeList(ActivityList *l)
{
    free(l->items);
    *l = (ActivityList){0};
}

/* En retard : fin passee et ni terminee ni annulee. */
int isDelayed(const Activity *a, Date d, Time t)
{
    if (a->status == STATUS_DONE || a->status == STATUS_CANCELLED) return 0;
    return toMinutes(a->date, a->start) + a->duration < toMinutes(d, t);
}

/* Conflit : chevauchement strict debutA < finB ET debutB < finA, en minutes absolues. */
int hasConflict(const Activity *a, const Activity *b)
{
    if (a->id == b->id || a->status == STATUS_CANCELLED || b->status == STATUS_CANCELLED) return 0;
    long sa = toMinutes(a->date, a->start), sb = toMinutes(b->date, b->start);
    return sa < sb + b->duration && sb < sa + a->duration;
}

static int sameText(const char *s, const char *t)
{
    while (*s && tolower((unsigned char)*s) == tolower((unsigned char)*t)) s++, t++;
    return *s == *t;
}

const Activity *findDuplicate(const ActivityList *l, const Activity *a)
{
    for (int i = 0; i < l->count; i++) {
        const Activity *b = &l->items[i];
        if (b->id != a->id && sameText(a->title, b->title) &&
            toMinutes(a->date, a->start) == toMinutes(b->date, b->start))
            return b;
    }
    return NULL;
}
