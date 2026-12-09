/* main.c : point d'entree, boucle principale, etat global
   Charge activities.txt, menu interactif, dispatch actions[10],
   sauvegarde auto apres chaque action, nettoyage a la sortie. */
#include <stdio.h>
#include "activity.h"
#include "input.h"
#include "reminder.h"
#include "storage.h"
#include "ui.h"
#include "undo.h"
#include "view.h"

static ActivityList list;     /* tableau dynamique : stockage principal */
static UndoNode *undo;        /* pile LIFO : historique */
static Date today;
static Time now;

/* ---------- Outils ---------- */

/* Compte les activites en retard */
static int countDelays(void)
{
    int n = 0;
    for (int i = 0; i < list.count; i++) n += isDelayed(&list.items[i], today, now);
    return n;
}

/* Compte les paires d'activites en conflit */
static int countConflicts(void)
{
    int n = 0;
    for (int i = 0; i < list.count; i++)
        for (int j = i + 1; j < list.count; j++)
            n += hasConflict(&list.items[i], &list.items[j]);
    return n;
}

/* Nouvel ecran : fond, bandeau, compteurs et titre de la section. */
static void screen(const char *title)
{
    getNow(&today, &now);
    ui_clear();
    view_header(today, now);
    view_chips(list.count, countDelays(), countConflicts(), undo_count(undo));
    if (title) ui_section(title);
}

/* Retourne 1 si l'activite peut etre enregistree : pas de doublon,
   et conflits eventuels acceptes par l'utilisateur. */
static int checkActivity(const Activity *a)
{
    const Activity *d = findDuplicate(&list, a);
    if (d) {
        ui_err("Doublon : #%d « %s » existe déjà à cette date et heure.", d->id, d->title);
        return 0;
    }
    int conflicts = 0;
    for (int i = 0; i < list.count; i++)
        if (hasConflict(a, &list.items[i])) {
            if (!conflicts++) { printf("\n"); ui_warn("Conflit d'horaire avec :"); }
            view_row(&list.items[i], today, now, 1);
        }
    return !conflicts || readInt("Enregistrer malgré le conflit ? (1 = oui, 2 = non) : ", 1, 2) == 1;
}

/* Empile une action pour l'annulation */
static void pushUndo(int type, const Activity *before, const Activity *after)
{
    if (!undo_push(&undo, type, before, after))
        ui_warn("Mémoire insuffisante : cette action ne pourra pas être annulée.");
}

/* Demande un ID et retourne l'activite correspondante */
static Activity *askActivity(const char *prompt)
{
    int id = readInt(prompt, 0, 1000000);
    Activity *a = id ? findActivity(&list, id) : NULL;
    if (id && !a) ui_err("Aucune activité avec l'ID %d.", id);
    return a;
}

/* ---------- Modules obligatoires ---------- */

/* Ajoute une activite (tache ou rendez-vous) */
static void doAdd(void)
{
    Activity a = {0};
    screen("Nouvelle activité");
    a.type = readInt("Type " C_DIM "(1 = Tâche, 2 = Rendez-vous)" THEME " : ", 1, 2);
    readText("Titre : ", a.title, TITLE_LEN, 0);
    readText("Description " C_DIM "(facultative)" THEME " : ", a.description, DESC_LEN, 1);
    a.date = readDate();
    a.start = readTime();
    a.duration = readInt("Durée en minutes " C_DIM "(1-1440)" THEME " : ", 1, 1440);
    a.priority = readInt("Priorité " C_DIM "(1 = Basse, 2 = Moyenne, 3 = Haute)" THEME " : ", 1, 3);
    a.status = readInt("État " C_DIM "(1 = Planifiée, 2 = En cours, 3 = Terminée, 4 = Annulée)" THEME " : ", 1, 4);

    if (!checkActivity(&a)) { ui_warn("Ajout abandonné."); return; }
    a.id = addActivity(&list, a);
    if (a.id < 0) { ui_err("Mémoire insuffisante."); return; }
    pushUndo(ACT_ADD, NULL, &a);
    sortActivities(&list);
    view_card(&a, today, now, "Créée : ");
    ui_ok("Activité #%d enregistrée.", a.id);
}

/* Consulte les activites avec filtres */
static void doList(void)
{
    static const char *const names[] = { "", "Toutes les activités", "Aujourd'hui", "Cette semaine",
                                         "Ce mois-ci", "Par état", "Par priorité" };
    screen("Consulter les activités");
    printf("  " C_KEY " 1 " THEME " Toutes   " C_KEY " 2 " THEME " Aujourd'hui   " C_KEY " 3 " THEME " Semaine   "
           C_KEY " 4 " THEME " Mois\n  " C_KEY " 5 " THEME " Par état   " C_KEY " 6 " THEME " Par priorité   "
           C_KEY " 0 " THEME " Retour\n\n");
    int ch = readInt("Votre choix : ", 0, 6), v = 0;
    if (!ch) return;
    if (ch == 5) v = readInt("État " C_DIM "(1 = Planifiée, 2 = En cours, 3 = Terminée, 4 = Annulée)" THEME " : ", 1, 4);
    if (ch == 6) v = readInt("Priorité " C_DIM "(1 = Basse, 2 = Moyenne, 3 = Haute)" THEME " : ", 1, 3);

    screen(names[ch]);
    int shown = 0;
    view_list_begin();
    for (int i = 0; i < list.count; i++) {
        Activity *a = &list.items[i];
        int ok = ch == 1 ||
                 (ch == 2 && dateToSerial(a->date) == dateToSerial(today)) ||
                 (ch == 3 && isDateInWeek(a->date, today)) ||
                 (ch == 4 && a->date.month == today.month && a->date.year == today.year) ||
                 (ch == 5 && a->status == v) ||
                 (ch == 6 && a->priority == v);
        if (ok) { view_list_item(a, today, now); shown++; }
    }
    if (!shown) view_empty("Aucune activité pour cette période.");
    printf("\n  " C_DIM "%d résultat%s   ·   " C_TASK "◆" C_DIM " tâche   " C_APPT "●" C_DIM " rendez-vous" THEME "\n",
           shown, shown > 1 ? "s" : "");
}

/* Modifie un champ d'une activite */
static void doModify(void)
{
    screen("Modifier une activité");
    Activity *a = askActivity("ID de l'activité à modifier " C_DIM "(0 = retour)" THEME " : ");
    if (!a) return;
    view_card(a, today, now, NULL);
    printf("\n  " C_KEY " 1 " THEME " Titre   " C_KEY " 2 " THEME " Description   " C_KEY " 3 " THEME
           " Horaire   " C_KEY " 4 " THEME " Priorité   " C_KEY " 0 " THEME " Retour\n\n");
    int ch = readInt("Que modifier ? ", 0, 4);
    if (!ch) return;

    Activity m = *a;
    switch (ch) {
    case 1: readText("Nouveau titre : ", m.title, TITLE_LEN, 0); break;
    case 2: readText("Nouvelle description : ", m.description, DESC_LEN, 1); break;
    case 3: m.date = readDate(); m.start = readTime();
            m.duration = readInt("Durée en minutes " C_DIM "(1-1440)" THEME " : ", 1, 1440); break;
    case 4: m.priority = readInt("Priorité " C_DIM "(1 = Basse, 2 = Moyenne, 3 = Haute)" THEME " : ", 1, 3); break;
    }
    if (!checkActivity(&m)) { ui_warn("Modification abandonnée."); return; }
    pushUndo(ACT_MODIFY, a, &m);
    *a = m;
    sortActivities(&list);
    view_card(&m, today, now, "Modifiée : ");
    ui_ok("Modification enregistrée.");
}

/* Supprime une activite apres confirmation */
static void doDelete(void)
{
    screen("Supprimer une activité");
    Activity *a = askActivity("ID de l'activité à supprimer " C_DIM "(0 = retour)" THEME " : ");
    if (!a) return;
    view_card(a, today, now, NULL);
    printf("\n");
    if (readInt(C_ERR "Supprimer définitivement ?" THEME " (1 = oui, 2 = non) : ", 1, 2) != 1) {
        ui_warn("Suppression abandonnée.");
        return;
    }
    int id = a->id;
    pushUndo(ACT_DELETE, a, NULL);
    removeActivity(&list, id);
    ui_ok("Activité #%d supprimée " C_DIM "(menu 8 pour annuler)" C_OK ".", id);
}

/* Suivi de l'avancement : Planifiee -> En cours -> Terminee / Annulee */
static void doStatus(void)
{
    screen("Suivi de l'avancement");
    Activity *a = askActivity("ID de l'activité " C_DIM "(0 = retour)" THEME " : ");
    if (!a) return;
    view_card(a, today, now, NULL);
    printf("\n  ");
    for (int s = STATUS_PLANNED; s <= STATUS_CANCELLED; s++)
        printf(C_KEY " %d " THEME " %s   ", s, STATUS_LABELS[s]);
    printf("\n\n");
    int s = readInt("Nouvel état : ", 1, 4);
    if (s == a->status) { ui_warn("L'activité est déjà dans cet état."); return; }
    Activity m = *a;
    m.status = s;
    pushUndo(ACT_MODIFY, a, &m);
    *a = m;
    ui_ok("Nouvel état : %s", STATUS_LABELS[s]);
}

/* Affiche retards et conflits */
static void doAudit(void)
{
    screen(NULL);
    int late = countDelays(), conf = countConflicts();

    ui_section("Activités en retard");
    for (int i = 0; i < list.count; i++)
        if (isDelayed(&list.items[i], today, now)) view_row(&list.items[i], today, now, 1);
    if (!late) view_empty("Aucun retard. Bravo !");

    ui_section("Conflits de planification");
    for (int i = 0, k = 0; i < list.count; i++)
        for (int j = i + 1; j < list.count; j++)
            if (hasConflict(&list.items[i], &list.items[j])) {
                printf("\n  " C_WARN "⇄ Conflit %d" THEME "\n", ++k);
                view_row(&list.items[i], today, now, 1);
                view_row(&list.items[j], today, now, 1);
            }
    if (!conf) view_empty("Aucun chevauchement d'horaires.");
}

/* ---------- Modules complementaires ---------- */

/* Bilan : repartition et taux de reussite */
static void doStats(void)
{
    int type[3] = {0}, prio[4] = {0}, st[5] = {0}, t = list.count;
    for (int i = 0; i < t; i++) {
        type[list.items[i].type]++;
        prio[list.items[i].priority]++;
        st[list.items[i].status]++;
    }
    screen("Bilan et statistiques");

    printf("\n  " C_TITLE "Par type" THEME "\n");
    printf("    " C_TASK "◆ Tâches       " THEME);
    ui_bar(type[1], t, 40, C_TASK);
    printf("  %d\n    " C_APPT "● Rendez-vous  " THEME, type[1]);
    ui_bar(type[2], t, 40, C_APPT);
    printf("  %d\n", type[2]);

    printf("\n  " C_TITLE "Par état" THEME "\n");
    static const char *const colors[] = { "", C_APPT, C_WARN, C_OK, C_DIM };
    for (int s = 1; s <= 4; s++) {
        printf("    ");
        ui_pad(STATUS_LABELS[s], 15);
        ui_bar(st[s], t, 40, colors[s]);
        printf("  %d\n", st[s]);
    }

    printf("\n  " C_TITLE "Par priorité" THEME "\n");
    static const char *const pcolors[] = { "", C_OK, C_ORANGE, C_ERR };
    for (int p = 3; p >= 1; p--) {
        printf("    ");
        ui_pad(PRIORITY_LABELS[p], 15);
        ui_bar(prio[p], t, 40, pcolors[p]);
        printf("  %d\n", prio[p]);
    }

    printf("\n  " C_TITLE "Taux de réussite" THEME " " C_DIM "(terminées / activités non annulées)" THEME "\n    ");
    ui_pad("", 15);
    ui_bar(st[3], t - st[4], 40, C_OK);
    printf("  " C_OK "%.0f %%" THEME "\n", t > st[4] ? st[3] * 100.0 / (t - st[4]) : 0.0);
}

/* Annulation de la derniere action (pile LIFO) */
static void doUndo(void)
{
    screen("Annuler la dernière action");
    int r = undo_last(&undo, &list);
    if (r == 1)      ui_ok("Dernière action annulée. Il reste %d action(s) annulable(s).", undo_count(undo));
    else if (r == 0) ui_warn("Rien à annuler.");
    else             ui_err("Annulation impossible.");
}

/* Rappels dans l'ordre chronologique (file FIFO) */
static void doRemind(void)
{
    ReminderQueue q = {0};
    int n = queue_build(&q, &list), i = 0;
    Activity a;
    char ln[8];
    if (!n) { screen("Rappels"); view_empty("Rien à faire : aucune activité en attente."); }
    while (dequeue(&q, &a)) {
        char title[32];
        snprintf(title, sizeof title, "Rappel %d / %d", ++i, n);
        screen(title);
        printf("    ");
        ui_bar(i, n, 50, C_ACCENT);
        printf("\n");
        view_card(&a, today, now, NULL);
        if (i < n) {
            printf("\n");
            readLine("Entrée = rappel suivant, q = quitter : ", ln, sizeof ln);
            if (ln[0] == 'q' || ln[0] == 'Q') break;
        }
    }
    queue_clear(&q);   /* libere les noeuds restants */
}

/* ---------- Ecran d'accueil ---------- */

/* Affiche une ligne de menu (deux colonnes) */
static void menuRow(int k1, const char *l1, int k2, const char *l2)
{
    char left[128];
    snprintf(left, sizeof left, C_KEY " %d " THEME " %s", k1, l1);
    ui_box_row("%s%*s" C_KEY " %d " THEME " %s", left, 36 - ui_width(left), "", k2, l2);
}

/* Ecran d'accueil : prochaines activites + menu */
static void home(const char *notice)
{
    screen(NULL);
    if (notice[0]) printf("%s", notice);

    ui_section("Prochaines activités");
    ReminderQueue q = {0};
    Activity a;
    int n = queue_build(&q, &list);
    view_list_begin();
    for (int i = 0; i < 5 && dequeue(&q, &a); i++) view_list_item(&a, today, now);
    if (n > 5) printf("    " C_DIM "… et %d autre(s) : menu 2 ou 9" THEME "\n", n - 5);
    if (!n) view_empty("Aucune activité en attente.");
    queue_clear(&q);

    printf("\n");
    ui_box_top("Menu");
    menuRow(1, "Ajouter une activité",   6, "Retards et conflits");
    menuRow(2, "Consulter",              7, "Bilan et statistiques");
    menuRow(3, "Modifier",               8, "Annuler la dernière action");
    menuRow(4, "Supprimer",              9, "Rappels");
    menuRow(5, "Suivi de l'avancement",  0, "Quitter");
    ui_box_bottom();
    printf("\n");
}

/* ---------- Programme principal ---------- */

/* Point d'entree : charge, boucle de menu, sauvegarde, nettoyage */
int main(void)
{
    char notice[256] = "";
    int ignored;
    ui_init();
    int loaded = loadActivities(&list, DATA_FILE, &ignored);
    sortActivities(&list);
    if (ignored)
        snprintf(notice, sizeof notice, "\n  " C_WARN "⚠ %d ligne(s) invalide(s) ignorée(s) dans %s" THEME "\n",
                 ignored, DATA_FILE);
    else if (!loaded)
        snprintf(notice, sizeof notice, "\n  " C_ACCENT "Bienvenue ! Commencez par ajouter une activité (1)." THEME "\n");

    void (*actions[])(void) = { NULL, doAdd, doList, doModify, doDelete, doStatus,
                                doAudit, doStats, doUndo, doRemind };
    for (;;) {
        home(notice);
        notice[0] = '\0';
        int ch = readInt("Votre choix : ", 0, 9);
        if (!ch || feof(stdin)) break;
        actions[ch]();
        if (!saveActivities(&list, DATA_FILE)) ui_err("Erreur d'écriture de %s.", DATA_FILE);
        ui_pause();
    }

    undo_clear(&undo);
    freeList(&list);
    ui_end();
    printf("Données sauvegardées dans %s. À bientôt !\n", DATA_FILE);
    return 0;
}
