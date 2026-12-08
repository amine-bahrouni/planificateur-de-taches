#ifndef REMINDER_H
#define REMINDER_H

#include "activity.h"

/* File FIFO (liste chainee) des rappels. Initialiser avec {0}. */
typedef struct QueueNode { Activity data; struct QueueNode *next; } QueueNode;
typedef struct { QueueNode *front, *rear; int count; } ReminderQueue;

int  enqueue(ReminderQueue *q, const Activity *a);
int  dequeue(ReminderQueue *q, Activity *out);
void queue_clear(ReminderQueue *q);

/* Vide la file puis enfile les activites non terminees / non annulees,
   dans l'ordre chronologique. Retourne le nombre d'elements. */
int  queue_build(ReminderQueue *q, const ActivityList *l);

#endif
