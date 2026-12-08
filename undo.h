#ifndef UNDO_H
#define UNDO_H

#include "activity.h"

/* Pile LIFO (liste chainee) : historique des actions annulables. */
enum { ACT_ADD, ACT_DELETE, ACT_MODIFY };

typedef struct UndoNode {
    int type;
    Activity before;   /* etat avant (DELETE, MODIFY) */
    Activity after;    /* etat apres (ADD, MODIFY)   */
    struct UndoNode *next;
} UndoNode;            /* la pile est un UndoNode * initialise a NULL */

int  undo_push(UndoNode **s, int type, const Activity *before, const Activity *after);
int  undo_pop(UndoNode **s, UndoNode *out);
int  undo_count(const UndoNode *s);
void undo_clear(UndoNode **s);
int  undo_last(UndoNode **s, ActivityList *l);   /* 1 ok, 0 pile vide, -1 echec */

#endif
