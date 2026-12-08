#include "undo.h"
#include <stdlib.h>
#include <string.h>

void undo_init(UndoStack *s)
{
    if (s)
        s->top = NULL;
}

void undo_clear(UndoStack *s)
{
    if (!s) return;

    UndoNode *current = s->top;
    while (current) {
        UndoNode *next = current->next;
        free(current);
        current = next;
    }
    s->top = NULL;
}

int undo_push(UndoStack *s, UndoRecord record)
{
    if (!s) return 0;

    UndoNode *node = (UndoNode *)malloc(sizeof(UndoNode));
    if (!node) return 0;

    node->data = record;
    node->next = s->top;
    s->top = node;
    return 1;
}

int undo_push_add(UndoStack *s, const Activity *added)
{
    if (!added) return 0;

    UndoRecord r;
    memset(&r, 0, sizeof(r));
    r.type = ACT_ADD;
    r.after = *added;
    return undo_push(s, r);
}

int undo_push_delete(UndoStack *s, const Activity *deleted)
{
    if (!deleted) return 0;

    UndoRecord r;
    memset(&r, 0, sizeof(r));
    r.type = ACT_DELETE;
    r.before = *deleted;
    return undo_push(s, r);
}

int undo_push_modify(UndoStack *s, const Activity *before, const Activity *after)
{
    if (!before || !after) return 0;

    UndoRecord r;
    memset(&r, 0, sizeof(r));
    r.type = ACT_MODIFY;
    r.before = *before;
    r.after = *after;
    return undo_push(s, r);
}

int undo_pop(UndoStack *s, UndoRecord *out)
{
    if (!s || !s->top) return 0;

    UndoNode *node = s->top;
    if (out)
        *out = node->data;

    s->top = node->next;
    free(node);
    return 1;
}

int undo_count(const UndoStack *s)
{
    if (!s) return 0;

    int count = 0;
    for (const UndoNode *n = s->top; n != NULL; n = n->next)
        count++;
    return count;
}

int undo_last(UndoStack *s, ActivityList *list)
{
    UndoRecord r;
    if (!list || !undo_pop(s, &r))
        return 0;

    switch (r.type) {
    case ACT_ADD:
        /* L'ajout est annule en supprimant l'activite ajoutee. */
        return removeActivity(list, r.after.id) ? 1 : -1;

    case ACT_DELETE: {
        /* La suppression est annulee en reinserant l'activite avec son ID d'origine. */
        if (findActivityById(list, r.before.id) != NULL)
            return -1;

        int id = addActivity(list, r.before);
        if (id != r.before.id)
            return -1;

        sortActivitiesChronological(list);
        return 1;
    }

    case ACT_MODIFY: {
        /* La modification est annulee en restaurant l'etat precedent. */
        Activity *current = findActivityById(list, r.before.id);
        if (!current)
            return -1;

        *current = r.before;
        sortActivitiesChronological(list);
        return 1;
    }
    }

    return -1;
}
