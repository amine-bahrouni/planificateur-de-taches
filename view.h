#ifndef VIEW_H
#define VIEW_H

#include "activity.h"

/* Affichage des activites (s'appuie sur ui.h pour les couleurs). */

extern const char *const TYPE_NAMES[];
extern const char *const STATUS_LABELS[];      /* avec icone et couleur */
extern const char *const PRIORITY_LABELS[];    /* avec icone et couleur */

void view_header(Date d, Time t);
void view_chips(int total, int late, int conflicts, int undoable);

/* Liste groupee par jour : view_list_begin() puis view_list_item() pour chaque activite. */
void view_list_begin(void);
void view_list_item(const Activity *a, Date today, Time now);
void view_row(const Activity *a, Date today, Time now, int withDate);
void view_empty(const char *msg);

void view_card(const Activity *a, Date today, Time now, const char *title);

#endif
