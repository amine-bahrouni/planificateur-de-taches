/* ============================================================
   Planificateur simplifié - version mono-fichier (sans ui.c)
   Compilation :
       gcc -Wall -Wextra -std=c11 main_simple.c activity.c date_utils.c storage.c undo.c reminder.c -o planificateur.exe
   ============================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "date_utils.h"
#include "activity.h"
#include "storage.h"
#include "undo.h"
#include "reminder.h"

#define DEFAULT_DATA_FILE "activities.txt"

/* ---------- Utilitaires de saisie simples ---------- */

static int readLineSafe(char *buf, int maxLen)
{
    if (!fgets(buf, maxLen, stdin)) { buf[0] = '\0'; return 0; }
    size_t len = strlen(buf);
    if (len && buf[len-1] == '\n') buf[--len] = '\0';
    if (len && buf[len-1] == '\r') buf[--len] = '\0';
    return 1;
}

static int readInt(const char *prompt, int minV, int maxV)
{
    char line[64]; int v;
    while (1) {
        printf("%s", prompt);
        if (!readLineSafe(line, sizeof(line))) return minV;
        if (sscanf(line, "%d", &v) == 1 && v >= minV && v <= maxV) return v;
        printf("  >> Entrez un nombre entre %d et %d.\n", minV, maxV);
    }
}

static void readString(const char *prompt, char *buf, int maxLen, int allowEmpty)
{
    while (1) {
        printf("%s", prompt);
        if (!readLineSafe(buf, maxLen)) { buf[0] = '\0'; return; }
        if (buf[0] != '\0' || allowEmpty) return;
        printf("  >> Ne peut pas être vide.\n");
    }
}

static Date readDate(const char *prompt)
{
    char line[64]; Date d;
    while (1) {
        printf("%s (JJ MM AAAA) : ", prompt);
        if (readLineSafe(line, sizeof(line)) &&
            sscanf(line, "%d %d %d", &d.day, &d.month, &d.year) == 3 &&
            isValidDate(d)) return d;
        printf("  >> Date invalide (ex: 25 12 2026).\n");
    }
}

static Time readTime(const char *prompt)
{
    char line[64]; Time t;
    while (1) {
        printf("%s (HH MM) : ", prompt);
        if (readLineSafe(line, sizeof(line)) &&
            sscanf(line, "%d %d", &t.hour, &t.minute) == 2 &&
            isValidTime(t)) return t;
        printf("  >> Heure invalide (0-23, 0-59).\n");
    }
}

/* ---------- Affichage ---------- */

static const char *typeStr(ActivityType t) { return t == TYPE_TASK ? "Tache" : "Rendez-vous"; }
static const char *prioStr(Priority p) { return p == PRIORITY_LOW ? "Basse" : p == PRIORITY_MEDIUM ? "Moyenne" : "Haute"; }
static const char *statStr(Status s) {
    return s == STATUS_PLANNED ? "Planifiee" : s == STATUS_IN_PROGRESS ? "En cours" :
           s == STATUS_DONE ? "Terminee" : "Annulee";
}

static void printAct(const Activity *a, Date nowD, Time nowT)
{
    Time end = getEndTime(a->start, a->duration);
    int late = isActivityDelayed(a, nowD, nowT);
    printf("------------------------------------------------------------\n");
    printf(" [%s #%d] %s%s\n", typeStr(a->type), a->id, a->title, late ? "  *** RETARD ***" : "");
    printf(" Date : %02d/%02d/%04d  %02d:%02d -> %02d:%02d (%d min)\n",
           a->date.day, a->date.month, a->date.year,
           a->start.hour, a->start.minute, end.hour, end.minute, a->duration);
    printf(" Priorite: %s | Etat: %s\n", prioStr(a->priority), statStr(a->status));
    if (a->description[0]) printf(" Details: %s\n", a->description);
}

static void printList(const ActivityList *list, const char *title, Date nowD, Time nowT)
{
    printf("\n=== %s (%d) ===\n", title, list ? list->count : 0);
    if (!list || list->count == 0) { printf("(vide)\n"); return; }
    for (int i = 0; i < list->count; i++) printAct(&list->items[i], nowD, nowT);
}

/* ---------- Actions principales ---------- */

static void doAdd(ActivityList *list, UndoStack *undo)
{
    Activity a = {0};
    printf("\n--- Nouvelle activite ---\n");
    a.type = readInt("Type (1=Tache, 2=Rendez-vous) : ", 1, 2);
    readString("Titre : ", a.title, TITLE_LEN, 0);
    readString("Description (optionnel) : ", a.description, DESC_LEN, 1);
    a.date = readDate("Date");
    a.start = readTime("Heure debut");
    a.duration = readInt("Duree (min) : ", 1, 1440);
    a.priority = readInt("Priorite (1=Basse,2=Moyenne,3=Haute) : ", 1, 3);
    a.status = readInt("Etat (1=Planifiee,2=En cours,3=Terminee,4=Annulee) : ", 1, 4);

    for (int i = 0; i < list->count; i++)
        if (checkConflict(&a, &list->items[i]))
            printf("  !! Conflit avec #%d %s\n", list->items[i].id, list->items[i].title);

    int id = addActivity(list, a);
    if (id > 0) {
        a.id = id;
        printf(">> Cree #%d\n", id);
        undo_push_add(undo, &a);
        sortActivitiesChronological(list);
    }
}

static void doList(ActivityList *list)
{
    Date today; Time now; getCurrentDateTime(&today, &now);
    printf("\n1) Tout  2) Aujourd'hui  3) Semaine  4) Mois  5) Par etat  6) Par priorite  0) Retour\n");
    int ch = readInt("Choix : ", 0, 6);
    if (ch == 0) return;

    sortActivitiesChronological(list);
    ActivityList *sub = createActivityList(list->count ? list->count : 4);
    const char *title = "Resultats";

    if (ch == 1) { printList(list, "Toutes", today, now); freeActivityList(sub); return; }

    for (int i = 0; i < list->count; i++) {
        int ok = 0;
        if (ch == 2) ok = isSameDate(list->items[i].date, today);
        else if (ch == 3) ok = isDateInWeek(list->items[i].date, today);
        else if (ch == 4) ok = isDateInMonth(list->items[i].date, today);
        else if (ch == 5) {
            int st = readInt("Etat (1..4) : ", 1, 4);
            ok = list->items[i].status == (Status)st;
            title = statStr((Status)st);
        }
        else if (ch == 6) {
            int pr = readInt("Priorite (1..3) : ", 1, 3);
            ok = list->items[i].priority == (Priority)pr;
            title = prioStr((Priority)pr);
        }
        if (ok) addActivity(sub, list->items[i]);
    }
    printList(sub, title, today, now);
    freeActivityList(sub);
}

static void doModify(ActivityList *list, UndoStack *undo)
{
    int id = readInt("ID a modifier (0=annuler) : ", 0, 1000000);
    if (!id) return;
    Activity *a = findActivityById(list, id);
    if (!a) { printf(">> Introuvable\n"); return; }

    Date today; Time now; getCurrentDateTime(&today, &now);
    printAct(a, today, now);

    printf("1)Titre 2)Desc 3)Date/Heure 4)Priorite 5)Etat 0)Annuler\n");
    int ch = readInt("Choix : ", 0, 5);
    if (!ch) return;

    Activity before = *a;
    switch (ch) {
        case 1: readString("Nouveau titre : ", a->title, TITLE_LEN, 0); break;
        case 2: readString("Nouvelle desc : ", a->description, DESC_LEN, 1); break;
        case 3: a->date = readDate("Date"); a->start = readTime("Heure"); a->duration = readInt("Duree : ",1,1440); break;
        case 4: a->priority = readInt("Priorite (1..3) : ",1,3); break;
        case 5: a->status = readInt("Etat (1..4) : ",1,4); break;
    }
    undo_push_modify(undo, &before, a);
    if (ch == 3) sortActivitiesChronological(list);
    printf(">> Modifie\n");
}

static void doDelete(ActivityList *list, UndoStack *undo)
{
    int id = readInt("ID a supprimer (0=annuler) : ", 0, 1000000);
    if (!id) return;
    Activity *a = findActivityById(list, id);
    if (!a) { printf(">> Introuvable\n"); return; }
    if (readInt("Confirmer (1=oui,2=non) : ", 1, 2) != 1) return;
    Activity copy = *a;
    if (removeActivity(list, id)) {
        undo_push_delete(undo, &copy);
        printf(">> Supprime\n");
    }
}

static void doStatus(ActivityList *list, UndoStack *undo)
{
    int id = readInt("ID (0=annuler) : ", 0, 1000000);
    if (!id) return;
    Activity *a = findActivityById(list, id);
    if (!a) { printf(">> Introuvable\n"); return; }
    Activity before = *a;
    a->status = readInt("Nouvel etat (1..4) : ", 1, 4);
    if (before.status != a->status) undo_push_modify(undo, &before, a);
    printf(">> Etat: %s\n", statStr(a->status));
}

static void doAudit(ActivityList *list)
{
    Date today; Time now; getCurrentDateTime(&today, &now);
    printf("\n=== AUDIT (%02d/%02d/%04d %02d:%02d) ===\n", today.day,today.month,today.year,now.hour,now.minute);
    int late=0, conf=0;
    for (int i=0;i<list->count;i++) if (isActivityDelayed(&list->items[i],today,now)) late++;
    for (int i=0;i<list->count;i++) for (int j=i+1;j<list->count;j++) if (checkConflict(&list->items[i],&list->items[j])) conf++;
    printf("Retards: %d  Conflits: %d\n", late, conf);
    if (late) {
        printf("\n-- Retards --\n");
        for (int i=0;i<list->count;i++) if (isActivityDelayed(&list->items[i],today,now)) printAct(&list->items[i],today,now);
    }
    if (conf) {
        printf("\n-- Conflits --\n");
        for (int i=0;i<list->count;i++) for (int j=i+1;j<list->count;j++)
            if (checkConflict(&list->items[i],&list->items[j])) {
                printAct(&list->items[i],today,now);
                printAct(&list->items[j],today,now);
                printf("\n");
            }
    }
}

static void doStats(ActivityList *list)
{
    int t=list->count, tasks=0, appt=0, pl=0, ip=0, dn=0, ca=0, lo=0, me=0, hi=0;
    for (int i=0;i<t;i++) {
        Activity *a=&list->items[i];
        a->type==TYPE_TASK?tasks++:appt++;
        a->status==STATUS_PLANNED?pl++:a->status==STATUS_IN_PROGRESS?ip++:a->status==STATUS_DONE?dn++:ca++;
        a->priority==PRIORITY_LOW?lo++:a->priority==PRIORITY_MEDIUM?me++:hi++;
    }
    printf("\n=== STATS ===\nTotal:%d  Taches:%d  RDV:%d\n",t,tasks,appt);
    printf("Planifiees:%d En cours:%d Terminees:%d Annulees:%d\n",pl,ip,dn,ca);
    if (t-ca>0) printf("Taux reussite: %.1f%%\n",dn*100.0/(t-ca));
    printf("Haute:%d Moyenne:%d Basse:%d\n",hi,me,lo);
}

static void doUndo(UndoStack *u, ActivityList *l)
{
    int r = undo_last(u, l);
    printf(r==1 ? ">> Annule (%d restantes)\n" : ">> Rien a annuler\n", undo_count(u));
}

static void doRemind(ActivityList *l)
{
    ReminderQueue q; reminder_queue_init(&q);
    int n = reminder_queue_build(&q, l);
    if (!n) { printf("(aucun rappel)\n"); return; }
    Date today; Time now; getCurrentDateTime(&today, &now);
    Activity cur; int i=0;
    while (reminder_dequeue(&q,&cur)) {
        printf("\n[%d/%d] ",++i,n); printAct(&cur,today,now);
        if (i<n) { printf("Entree=suivant q=quitter: "); char ln[8]; readLineSafe(ln,8); if(ln[0]=='q') break; }
    }
    reminder_queue_clear(&q);
}

/* ---------- Persistance ---------- */

static int saveOrWarn(ActivityList *list)
{
    return saveActivitiesToFile(list, DEFAULT_DATA_FILE) ? 1 :
           (printf("!! Erreur ecriture %s\n", DEFAULT_DATA_FILE), 0);
}

/* ---------- Main ---------- */

int main(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    ActivityList *list = createActivityList(16);
    if (!list) return 1;
    UndoStack undo; undo_init(&undo);

    int loaded = loadActivitiesFromFile(list, DEFAULT_DATA_FILE);
    if (loaded) {
        sortActivitiesChronological(list);
        printf("[OK] %d activites chargees\n", loaded);
        Date td; Time tn; getCurrentDateTime(&td,&tn);
        int late=0,conf=0;
        for(int i=0;i<list->count;i++) if(isActivityDelayed(&list->items[i],td,tn)) late++;
        for(int i=0;i<list->count;i++) for(int j=i+1;j<list->count;j++) if(checkConflict(&list->items[i],&list->items[j])) conf++;
        if(late) printf("[!] %d en retard\n",late);
        if(conf) printf("[!] %d conflits\n",conf);
    } else printf("[OK] Demarrage vierge\n");

    while (1) {
        Date td; Time tn; getCurrentDateTime(&td,&tn);
        printf("\n=== PLANIFICATEUR (%02d/%02d/%04d %02d:%02d) ===\n", td.day,td.month,td.year,tn.hour,tn.minute);
        printf("1.Ajouter 2.Lister 3.Modifier 4.Supprimer 5.Etat 6.Audit 7.Stats 8.Undo 9.Rappels 0.Quitter\n");
        int ch = readInt("Choix : ", 0, 9);
        if (ch == 0) break;
        switch (ch) {
            case 1: doAdd(list,&undo); saveOrWarn(list); break;
            case 2: doList(list); break;
            case 3: doModify(list,&undo); saveOrWarn(list); break;
            case 4: doDelete(list,&undo); saveOrWarn(list); break;
            case 5: doStatus(list,&undo); saveOrWarn(list); break;
            case 6: doAudit(list); break;
            case 7: doStats(list); break;
            case 8: doUndo(&undo,list); saveOrWarn(list); break;
            case 9: doRemind(list); break;
        }
    }

    saveOrWarn(list);
    printf("Sauvegarde OK. Au revoir !\n");
    undo_clear(&undo);
    freeActivityList(list);
    return 0;
}
