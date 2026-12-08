#ifndef STORAGE_H
#define STORAGE_H

#include "activity.h"

#define DEFAULT_DATA_FILE "activities.txt"

/* Sauvegarde la liste complète dans un fichier texte formaté */
int saveActivitiesToFile(const ActivityList *list, const char *filename);

/* Charge les activités depuis un fichier texte (renvoie le nombre d'activités lues) */
int loadActivitiesFromFile(ActivityList *list, const char *filename);

#endif /* STORAGE_H */
