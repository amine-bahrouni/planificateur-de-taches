#ifndef REMINDER_H
#define REMINDER_H

#include "activity.h"

typedef struct ReminderNode {
    Activity            data;
    struct ReminderNode *next;
} ReminderNode;

typedef struct {
    ReminderNode *front;
    ReminderNode *rear;
    int           count;
} ReminderQueue;

void reminder_queue_init(ReminderQueue *q);
void reminder_queue_clear(ReminderQueue *q);

/* Enfile une copie de l'activite. Retourne 1 si succes, 0 sinon. */
int reminder_enqueue(ReminderQueue *q, const Activity *a);

/* Defile. Retourne 0 si la file est vide. */
int reminder_dequeue(ReminderQueue *q, Activity *out);

/* Reconstruit la file : activites non terminees et non annulees,
   triees par date puis heure. Retourne le nombre d'elements enfiles. */
int reminder_queue_build(ReminderQueue *q, const ActivityList *list);

int reminder_queue_count(const ReminderQueue *q);

#endif /* REMINDER_H */
