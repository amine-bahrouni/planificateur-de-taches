/* view.c : affichage des activites
   En-tete, puces (total/retards/conflits/undo), liste groupee par jour,
   ligne activite, fiche detaillee. Utilise ui.h pour couleurs. */
#include "view.h"
#include "ui.h"
#include <stdio.h>

const char *const TYPE_NAMES[] = { "?", "Tâche", "Rendez-vous" };

const char *const STATUS_LABELS[] = {
    "?",
    C_APPT   "○ Planifiée" THEME,
    C_WARN   "◐ En cours"  THEME,
    C_OK     "✔ Terminée"  THEME,
    C_DIM    "✖ Annulée"   THEME,
};

const char *const PRIORITY_LABELS[] = {
    "?",
    C_OK     "▼ Basse"   THEME,
    C_ORANGE "■ Moyenne" THEME,
    C_ERR    "▲ Haute"   THEME,
};

static const char *const DAYS[] = { "Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi", "Dimanche" };
static const char *const MONTHS[] = { "", "janvier", "février", "mars", "avril", "mai", "juin", "juillet",
                                      "août", "septembre", "octobre", "novembre", "décembre" };

/* Icone selon le type (tache ou rendez-vous) */
static const char *typeIcon(int type) { return type == TYPE_TASK ? C_TASK "◆" THEME : C_APPT "●" THEME; }

/* En-tete : titre et date/heure actuelles */
void view_header(Date d, Time t)
{
    char right[64];
    snprintf(right, sizeof right, "%s %02d/%02d/%04d · %02d:%02d",
             DAYS[dayOfWeek(d)], d.day, d.month, d.year, t.hour, t.minute);
    printf("\n");
    ui_band("◆ PLANIFICATEUR  ·  Tâches & Rendez-vous", right);
}

/* Ligne de compteurs : total, retards, conflits, annulables */
void view_chips(int total, int late, int conflicts, int undoable)
{
    printf("  " C_ACCENT "● %d" THEME " activité%s   ", total, total > 1 ? "s" : "");
    printf("%s⚠ %d" THEME " en retard   ", late ? C_ERR : C_DIM, late);
    printf("%s⇄ %d" THEME " conflit%s   ", conflicts ? C_WARN : C_DIM, conflicts, conflicts > 1 ? "s" : "");
    printf(C_DIM "↶ %d annulable%s" THEME "\n", undoable, undoable > 1 ? "s" : "");
}

/* ---------- Liste groupee par jour ---------- */

static long lastDay;

/* Prepare l'affichage groupe par jour */
void view_list_begin(void) { lastDay = -1000000; }

/* Titre de jour (avec aujourd'hui/demain/hier) */
static void dayHeader(Date d, Date today)
{
    long diff = dateToSerial(d) - dateToSerial(today);
    const char *color = diff < 0 ? C_DIM : diff == 0 ? C_WARN : C_ACCENT;
    const char *tag = diff == 0 ? "  · aujourd'hui" : diff == 1 ? "  · demain" : diff == -1 ? "  · hier" : "";
    printf("\n  %s▌ %s %d %s %d%s" THEME "\n", color, DAYS[dayOfWeek(d)], d.day, MONTHS[d.month], d.year, tag);
}

/* Element de liste (ajoute un titre si le jour change) */
void view_list_item(const Activity *a, Date today, Time now)
{
    long day = dateToSerial(a->date);
    if (day != lastDay) dayHeader(a->date, today);
    lastDay = day;
    view_row(a, today, now, 0);
}

/* Une ligne : icone, #id, horaire, titre, priorite, etat, retard. */
void view_row(const Activity *a, Date today, Time now, int withDate)
{
    char when[40], id[8];
    int end = (a->start.hour * 60 + a->start.minute + a->duration) % 1440;
    if (withDate)
        snprintf(when, sizeof when, "%02d/%02d %02d:%02d→%02d:%02d", a->date.day, a->date.month,
                 a->start.hour, a->start.minute, end / 60, end % 60);
    else
        snprintf(when, sizeof when, "%02d:%02d → %02d:%02d", a->start.hour, a->start.minute, end / 60, end % 60);
    snprintf(id, sizeof id, "#%d", a->id);

    int closed = a->status == STATUS_DONE || a->status == STATUS_CANCELLED;
    printf("  %s ", typeIcon(a->type));
    printf(C_DIM); ui_pad(id, 4); printf(THEME " ");
    ui_pad(when, withDate ? 18 : 14);
    printf("  %s", closed ? C_DIM : "");
    ui_pad(a->title, withDate ? 17 : 21);
    printf(THEME " ");
    ui_pad(PRIORITY_LABELS[a->priority], 10);
    ui_pad(STATUS_LABELS[a->status], 12);
    if (isDelayed(a, today, now)) printf(C_ERR "⚠ RETARD" THEME);
    printf("\n");
}

/* Message quand la liste est vide */
void view_empty(const char *msg)
{
    printf("\n    " C_DIM "%s" THEME "\n", msg);
}

/* ---------- Fiche detaillee ---------- */

/* Fiche detaillee d'une activite */
void view_card(const Activity *a, Date today, Time now, const char *title)
{
    char head[64], dur[24];
    int end = (a->start.hour * 60 + a->start.minute + a->duration) % 1440;
    if (a->duration >= 60) snprintf(dur, sizeof dur, "%d h %02d", a->duration / 60, a->duration % 60);
    else snprintf(dur, sizeof dur, "%d min", a->duration);
    snprintf(head, sizeof head, "%s%s #%d", title ? title : "", TYPE_NAMES[a->type], a->id);

    printf("\n");
    ui_box_top(head);
    ui_box_row("%s " C_TITLE "%s" THEME "%s", typeIcon(a->type), a->title,
               isDelayed(a, today, now) ? "   " C_ERR "⚠ EN RETARD" THEME : "");
    ui_box_row(C_DIM "Quand    " THEME "%s %d %s %d  ·  %02d:%02d → %02d:%02d  (%s)",
               DAYS[dayOfWeek(a->date)], a->date.day, MONTHS[a->date.month], a->date.year,
               a->start.hour, a->start.minute, end / 60, end % 60, dur);
    ui_box_row(C_DIM "Priorité " THEME "%s      " C_DIM "État " THEME "%s",
               PRIORITY_LABELS[a->priority], STATUS_LABELS[a->status]);
    if (a->description[0]) ui_box_row(C_DIM "Détails  " THEME "%s", a->description);
    ui_box_bottom();
}
