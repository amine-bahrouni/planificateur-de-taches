/* storage.c : persistence des donnees
   Sauvegarde/chargement activities.txt (format pipe), ecriture atomique via .tmp,
   validation stricte au chargement, ignore lignes corrompues. */
#include "storage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Format : ligne "#nextId=N" puis une activite par ligne :
   id|type|titre|description|jour|mois|annee|heure|minute|duree|priorite|etat */

/* Sauvegarde atomique : ecrit .tmp puis rename */
int saveActivities(const ActivityList *l, const char *file)
{
    char tmp[260];
    snprintf(tmp, sizeof tmp, "%s.tmp", file);

    FILE *f = fopen(tmp, "w");
    if (!f) return 0;
    fprintf(f, "#nextId=%d\n", l->lastId + 1);
    for (int i = 0; i < l->count; i++) {
        const Activity *a = &l->items[i];
        fprintf(f, "%d|%d|%s|%s|%d|%d|%d|%d|%d|%d|%d|%d\n", a->id, a->type, a->title,
                a->description, a->date.day, a->date.month, a->date.year, a->start.hour,
                a->start.minute, a->duration, a->priority, a->status);
    }
    int err = ferror(f);
    if (fclose(f) != 0 || err) { remove(tmp); return 0; }

    /* Remplace l'ancien fichier seulement si ecriture reussie */
    remove(file);
    return rename(tmp, file) == 0;
}

/* Convertit chaine en entier strict (pas de caracteres en trop) */
static int toInt(const char *s, int *out)
{
    char *end;
    *out = (int)strtol(s, &end, 10);
    return end != s && *end == '\0';
}

/* Charge activites depuis fichier, ignore lignes invalides */
int loadActivities(ActivityList *l, const char *file, int *ignored)
{
    *ignored = 0;
    FILE *f = fopen(file, "r");
    if (!f) return 0;   /* premier lancement : pas d'erreur */

    char line[1024];
    int loaded = 0, n;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (!line[0]) continue;

        if (sscanf(line, "#nextId=%d", &n) == 1) {
            if (n - 1 > l->lastId) l->lastId = n - 1;
            continue;
        }

        /* Decoupage sur '|' (champs vides conserves) */
        char *fld[12], *p = line;
        n = 0;
        for (fld[n++] = p; n < 12 && (p = strchr(p, '|')); fld[n++] = ++p) *p = '\0';

        Activity a = {0};
        int *num[] = { &a.id, &a.type, NULL, NULL, &a.date.day, &a.date.month, &a.date.year,
                       &a.start.hour, &a.start.minute, &a.duration, &a.priority, &a.status };
        int ok = n == 12;
        for (int i = 0; i < 12 && ok; i++)
            if (num[i]) ok = toInt(fld[i], num[i]);

        if (!ok || a.id <= 0 || findActivity(l, a.id) || fld[2][0] == '\0' ||
            a.type < TYPE_TASK || a.type > TYPE_APPOINTMENT ||
            a.priority < PRIORITY_LOW || a.priority > PRIORITY_HIGH ||
            a.status < STATUS_PLANNED || a.status > STATUS_CANCELLED ||
            !isValidDate(a.date) || !isValidTime(a.start) ||
            a.duration < 1 || a.duration > 1440) {
            (*ignored)++;
            continue;
        }

        snprintf(a.title, TITLE_LEN, "%s", fld[2]);
        snprintf(a.description, DESC_LEN, "%s", fld[3]);
        if (findDuplicate(l, &a) || addActivity(l, a) <= 0) { (*ignored)++; continue; }
        loaded++;
    }
    fclose(f);
    return loaded;
}
