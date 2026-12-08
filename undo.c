#include "undo.h"
#include <stdlib.h>

int undo_push(UndoNode **s, int type, const Activity *before, const Activity *after)
{
    UndoNode *n = calloc(1, sizeof *n);
    if (!n) return 0;
    n->type = type;
    if (before) n->before = *before;
    if (after)  n->after = *after;
    n->next = *s;          /* empile en tete */
    *s = n;
    return 1;
}

int undo_pop(UndoNode **s, UndoNode *out)
{
    UndoNode *n = *s;
    if (!n) return 0;
    *out = *n;
    *s = n->next;          /* depile en tete */
    free(n);
    return 1;
}

int undo_count(const UndoNode *s)
{
    int c = 0;
    for (; s; s = s->next) c++;
    return c;
}

void undo_clear(UndoNode **s)
{
    UndoNode r;
    while (undo_pop(s, &r)) {}
}

/* Applique l'operation inverse, sans re-empiler. */
int undo_last(UndoNode **s, ActivityList *l)
{
    UndoNode r;
    if (!undo_pop(s, &r)) return 0;

    Activity *cur;
    switch (r.type) {
    case ACT_ADD:
        return removeActivity(l, r.after.id) ? 1 : -1;
    case ACT_DELETE:   /* reinsertion avec l'ID d'origine */
        if (findActivity(l, r.before.id) || addActivity(l, r.before) != r.before.id) return -1;
        break;
    case ACT_MODIFY:
        if (!(cur = findActivity(l, r.before.id))) return -1;
        *cur = r.before;
        break;
    }
    sortActivities(l);
    return 1;
}
