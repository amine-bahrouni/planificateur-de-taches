#include "reminder.h"
#include <stdlib.h>

void reminder_queue_init(ReminderQueue *q)
{
    if (!q) return;

    q->front = NULL;
    q->rear = NULL;
    q->count = 0;
}

void reminder_queue_clear(ReminderQueue *q)
{
    if (!q) return;

    ReminderNode *current = q->front;
    while (current) {
        ReminderNode *next = current->next;
        free(current);
        current = next;
    }

    q->front = NULL;
    q->rear = NULL;
    q->count = 0;
}

int reminder_enqueue(ReminderQueue *q, const Activity *a)
{
    if (!q || !a) return 0;

    ReminderNode *node = (ReminderNode *)malloc(sizeof(ReminderNode));
    if (!node) return 0;

    node->data = *a;
    node->next = NULL;

    if (q->rear)
        q->rear->next = node;
    else
        q->front = node;

    q->rear = node;
    q->count++;
    return 1;
}

int reminder_dequeue(ReminderQueue *q, Activity *out)
{
    if (!q || !q->front) return 0;

    ReminderNode *node = q->front;
    if (out)
        *out = node->data;

    q->front = node->next;
    if (!q->front)
        q->rear = NULL;   /* la file est devenue vide */

    free(node);
    q->count--;
    return 1;
}

int reminder_queue_build(ReminderQueue *q, const ActivityList *list)
{
    if (!q) return 0;

    reminder_queue_clear(q);
    if (!list || list->count == 0) return 0;

    ActivityList *sorted = createActivityList(list->count);
    if (!sorted) return 0;

    for (int i = 0; i < list->count; i++) {
        const Activity *a = &list->items[i];
        if (a->status == STATUS_DONE || a->status == STATUS_CANCELLED)
            continue;
        addActivity(sorted, *a);
    }

    sortActivitiesChronological(sorted);

    int enqueued = 0;
    for (int i = 0; i < sorted->count; i++) {
        if (reminder_enqueue(q, &sorted->items[i]))
            enqueued++;
    }

    freeActivityList(sorted);
    return enqueued;
}

int reminder_queue_count(const ReminderQueue *q)
{
    return q ? q->count : 0;
}
