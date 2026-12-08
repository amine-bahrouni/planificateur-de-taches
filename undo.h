#ifndef UNDO_H
#define UNDO_H

#include "activity.h"

typedef enum {
    ACT_ADD,
    ACT_DELETE,
    ACT_MODIFY
} ActionType;

typedef struct {
    ActionType type;
    Activity   before;   /* etat avant (DELETE et MODIFY) */
    Activity   after;    /* etat apres  (ADD et MODIFY)    */
} UndoRecord;

typedef struct UndoNode {
    UndoRecord      data;
    struct UndoNode *next;
} UndoNode;

typedef struct {
    UndoNode *top;
} UndoStack;

void undo_init(UndoStack *s);
void undo_clear(UndoStack *s);

/* Empile une action. Retourne 1 en cas de succes, 0 si allocation impossible. */
int undo_push(UndoStack *s, UndoRecord record);
int undo_push_add(UndoStack *s, const Activity *added);
int undo_push_delete(UndoStack *s, const Activity *deleted);
int undo_push_modify(UndoStack *s, const Activity *before, const Activity *after);

/* Depile. Retourne 0 si la pile est vide. */
int undo_pop(UndoStack *s, UndoRecord *out);
int undo_count(const UndoStack *s);

/* Annule la derniere action :
   retourne 0 si la pile est vide, 1 si l'annulation a reussi, -1 sinon. */
int undo_last(UndoStack *s, ActivityList *list);

#endif /* UNDO_H */
