#include "reminder.h"
#include <stdlib.h>

int enqueue(ReminderQueue *q, const Activity *a)
{
    QueueNode *n = malloc(sizeof *n);
    if (!n) return 0;
    n->data = *a;
    n->next = NULL;
    if (q->rear) q->rear->next = n; else q->front = n;   /* ajout en queue */
    q->rear = n;
    q->count++;
    return 1;
}

int dequeue(ReminderQueue *q, Activity *out)
{
    QueueNode *n = q->front;
    if (!n) return 0;
    *out = n->data;
    q->front = n->next;                                  /* retrait en tete */
    if (!q->front) q->rear = NULL;
    free(n);
    q->count--;
    return 1;
}

void queue_clear(ReminderQueue *q)
{
    Activity tmp;
    while (dequeue(q, &tmp)) {}
}

int queue_build(ReminderQueue *q, const ActivityList *l)
{
    queue_clear(q);
    ActivityList tmp = {0};
    for (int i = 0; i < l->count; i++)
        if (l->items[i].status != STATUS_DONE && l->items[i].status != STATUS_CANCELLED)
            addActivity(&tmp, l->items[i]);
    sortActivities(&tmp);
    for (int i = 0; i < tmp.count; i++) enqueue(q, &tmp.items[i]);
    freeList(&tmp);
    return q->count;
}
