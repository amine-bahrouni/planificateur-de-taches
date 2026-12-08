#ifndef STORAGE_H
#define STORAGE_H

#include "activity.h"

#define DATA_FILE "activities.txt"

/* Ecrit dans un fichier temporaire puis le renomme : 1 si succes. */
int saveActivities(const ActivityList *l, const char *file);

/* Retourne le nombre d'activites chargees (0 si le fichier n'existe pas).
   *ignored recoit le nombre de lignes invalides ignorees. */
int loadActivities(ActivityList *l, const char *file, int *ignored);

#endif
