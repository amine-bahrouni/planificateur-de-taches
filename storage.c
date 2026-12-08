#include "storage.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Decoupe une ligne selon le separateur '|'. Les champs vides sont conserves.
   Retourne le nombre de champs trouves (au plus maxFields). */
static int splitFields(char *line, char *fields[], int maxFields)
{
    int count = 0;
    char *p = line;

    while (count < maxFields) {
        fields[count++] = p;

        char *sep = strchr(p, '|');
        if (!sep)
            break;

        *sep = '\0';
        p = sep + 1;
    }
    return count;
}

/* Parse un entier strictement (refuse les chaines vides ou les caracteres en trop). */
static int parseIntStrict(const char *s, int *out)
{
    if (!s || *s == '\0')
        return 0;

    errno = 0;
    char *end = NULL;
    long val = strtol(s, &end, 10);

    if (errno == ERANGE || end == s || *end != '\0')
        return 0;
    if (val < INT_MIN || val > INT_MAX)
        return 0;

    *out = (int)val;
    return 1;
}

int saveActivitiesToFile(const ActivityList *list, const char *filename)
{
    if (!list || !filename)
        return 0;

    FILE *f = fopen(filename, "w");
    if (!f)
        return 0;

    /* Metadonnee : conserve le prochain identifiant pour eviter toute reutilisation. */
    fprintf(f, "#nextId=%d\n", list->nextId);

    for (int i = 0; i < list->count; i++) {
        const Activity *a = &list->items[i];
        /* Format : id|type|title|description|day|month|year|hour|minute|duration|priority|status */
        fprintf(f, "%d|%d|%s|%s|%d|%d|%d|%d|%d|%d|%d|%d\n",
                a->id,
                (int)a->type,
                a->title,
                a->description,
                a->date.day,
                a->date.month,
                a->date.year,
                a->start.hour,
                a->start.minute,
                a->duration,
                (int)a->priority,
                (int)a->status);
    }

    int writeErr = ferror(f);
    if (fclose(f) != 0 || writeErr)
        return 0;

    return 1;
}

int loadActivitiesFromFile(ActivityList *list, const char *filename)
{
    if (!list || !filename)
        return 0;

    FILE *f = fopen(filename, "r");
    if (!f) {
        /* Fichier inexistant au premier lancement, ce n'est pas une erreur bloquante */
        return 0;
    }

    char line[1024];
    int loaded = 0;

    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = '\0';

        /* Ligne de metadonnees : prochain identifiant. */
        if (strncmp(line, "#nextId=", 8) == 0) {
            int savedNext = 0;
            if (parseIntStrict(line + 8, &savedNext) && savedNext > list->nextId) {
                list->nextId = savedNext;
            }
            continue;
        }

        if (line[0] == '\0')
            continue;

        char *fields[12];
        int n = splitFields(line, fields, 12);
        if (n != 12)
            continue;

        int id, typeVal, day, month, year, hour, minute, duration, prioVal, statVal;
        if (!parseIntStrict(fields[0], &id)       ||
            !parseIntStrict(fields[1], &typeVal)  ||
            !parseIntStrict(fields[4], &day)      ||
            !parseIntStrict(fields[5], &month)    ||
            !parseIntStrict(fields[6], &year)     ||
            !parseIntStrict(fields[7], &hour)     ||
            !parseIntStrict(fields[8], &minute)   ||
            !parseIntStrict(fields[9], &duration) ||
            !parseIntStrict(fields[10], &prioVal) ||
            !parseIntStrict(fields[11], &statVal)) {
            continue;
        }

        Activity a;
        memset(&a, 0, sizeof(Activity));

        a.id          = id;
        a.type        = (ActivityType)typeVal;
        a.date.day    = day;
        a.date.month  = month;
        a.date.year   = year;
        a.start.hour  = hour;
        a.start.minute = minute;
        a.duration    = duration;
        a.priority    = (Priority)prioVal;
        a.status      = (Status)statVal;

        /* Validation des donnees lues : on ignore les lignes corrompues. */
        if (a.id <= 0 || fields[2][0] == '\0')
            continue;
        if (a.type != TYPE_TASK && a.type != TYPE_APPOINTMENT)
            continue;
        if (a.priority < PRIORITY_LOW || a.priority > PRIORITY_HIGH)
            continue;
        if (a.status < STATUS_PLANNED || a.status > STATUS_CANCELLED)
            continue;
        if (!isValidDate(a.date) || !isValidTime(a.start))
            continue;
        if (a.duration < 1 || a.duration > 1440)
            continue;

        strncpy(a.title, fields[2], TITLE_LEN - 1);
        a.title[TITLE_LEN - 1] = '\0';
        strncpy(a.description, fields[3], DESC_LEN - 1);
        a.description[DESC_LEN - 1] = '\0';

        if (addActivity(list, a) > 0) {
            loaded++;
        }
    }

    fclose(f);
    return loaded;
}
