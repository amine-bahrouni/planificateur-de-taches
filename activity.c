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
    memmove(a, a + 1, sizeof(Activity) * (size_t)(l->count - i - 1));
    l->count--;
    return 1;
}

Activity *findActivity(ActivityList *l, int id)
{
    for (int i = 0; i < l->count; i++)
        if (l->items[i].id == id) return &l->items[i];
    return NULL;
}

static int byStart(const void *p, const void *q)
{
    const Activity *a = p, *b = q;
    long x = toMinutes(a->date, a->start), y = toMinutes(b->date, b->start);
    return (x > y) - (x < y);
}

void sortActivities(ActivityList *l)
{
    if (l->count > 1) qsort(l->items, (size_t)l->count, sizeof(Activity), byStart);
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
