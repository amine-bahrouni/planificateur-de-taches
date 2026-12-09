/* tests.c : suite de tests unitaires (70 tests)
   Dates, conflits, retards, tableau/fichier, doublons, pile undo, file rappels.
   Macro CHECK, usines act/mk, retour 0 si tout passe. */
#include "activity.h"
#include "reminder.h"
#include "storage.h"
#include "undo.h"
#include <stdio.h>
#include <string.h>

static int total, passed;

/* Macro d'assertion : affiche PASS ou FAIL */
#define CHECK(name, expr) do { total++; \
    if (expr) { passed++; printf("  [PASS] %s\n", name); } \
    else printf("  [FAIL] %s (ligne %d)\n", name, __LINE__); } while (0)

/* Fabrique une activite de test complete */
static Activity act(int id, Date d, int h, int m, int dur, int status)
{
    Activity a = { .id = id, .type = TYPE_TASK, .title = "T", .date = d,
                   .start = { h, m }, .duration = dur, .priority = PRIORITY_MEDIUM, .status = status };
    return a;
}

/* Raccourci : activite de mai 2026 */
static Activity mk(int id, int day, int hour, int status) { return act(id, (Date){ day, 5, 2026 }, hour, 0, 30, status); }

/* Tests des dates, semaines et conversions */
static void test_dates(void)
{
    printf("\n=== 1. Dates ===\n");
    CHECK("2024 bissextile", isLeapYear(2024));
    CHECK("2025 non bissextile", !isLeapYear(2025));
    CHECK("2000 bissextile", isLeapYear(2000));
    CHECK("2100 non bissextile", !isLeapYear(2100));
    CHECK("Fevrier 2024 = 29", daysInMonth(2, 2024) == 29);
    CHECK("Fevrier 2025 = 28", daysInMonth(2, 2025) == 28);
    CHECK("Avril = 30", daysInMonth(4, 2026) == 30);
    CHECK("31/12/2026 valide", isValidDate((Date){ 31, 12, 2026 }));
    CHECK("31/04/2026 invalide", !isValidDate((Date){ 31, 4, 2026 }));
    CHECK("23:59 valide", isValidTime((Time){ 23, 59 }));
    CHECK("24:00 invalide", !isValidTime((Time){ 24, 0 }));

    Date lun = { 7, 12, 2026 };
    CHECK("Vendredi meme semaine que lundi", isDateInWeek((Date){ 11, 12, 2026 }, lun));
    CHECK("Dimanche meme semaine que lundi", isDateInWeek((Date){ 13, 12, 2026 }, lun));
    CHECK("Lundi suivant hors semaine", !isDateInWeek((Date){ 14, 12, 2026 }, lun));
    CHECK("Dimanche precedent hors semaine", !isDateInWeek((Date){ 6, 12, 2026 }, lun));
    CHECK("Date invalide refusee", !isDateInWeek((Date){ 31, 2, 2026 }, lun));
    CHECK("dateToSerial(01/01/1970) == 0", dateToSerial((Date){ 1, 1, 1970 }) == 0);
    CHECK("28/02 -> 01/03/2024 = 2 jours",
          dateToSerial((Date){ 1, 3, 2024 }) - dateToSerial((Date){ 28, 2, 2024 }) == 2);
}

/* Tests des conflits d'horaires */
static void test_conflicts(void)
{
    printf("\n=== 2. Conflits ===\n");
    Date d = { 10, 5, 2026 }, next = { 11, 5, 2026 };
    Activity a1 = act(1, d, 10, 0, 60, STATUS_PLANNED);
    Activity a2 = act(2, d, 10, 30, 45, STATUS_PLANNED);
    Activity a3 = act(3, d, 11, 0, 30, STATUS_PLANNED);
    Activity a4 = act(4, d, 10, 0, 60, STATUS_CANCELLED);
    Activity a5 = act(5, next, 10, 0, 60, STATUS_PLANNED);
    Activity night = act(6, d, 23, 30, 120, STATUS_PLANNED);
    Activity early = act(7, next, 0, 30, 30, STATUS_PLANNED);
    Activity toMidnight = act(8, d, 23, 0, 60, STATUS_PLANNED);
    Activity fromMidnight = act(9, next, 0, 0, 60, STATUS_PLANNED);

    CHECK("Chevauchement partiel", hasConflict(&a1, &a2));
    CHECK("Consecutives : pas de conflit", !hasConflict(&a1, &a3));
    CHECK("Annulee : pas de conflit", !hasConflict(&a1, &a4));
    CHECK("Autre jour : pas de conflit", !hasConflict(&a1, &a5));
    CHECK("Avec elle-meme : pas de conflit", !hasConflict(&a1, &a1));
    CHECK("A cheval sur minuit : conflit", hasConflict(&night, &early));
    CHECK("Fin a minuit / debut a minuit : pas de conflit", !hasConflict(&toMidnight, &fromMidnight));
}

/* Tests des retards */
static void test_delays(void)
{
    printf("\n=== 3. Retards ===\n");
    Date today = { 7, 12, 2026 }, yesterday = { 6, 12, 2026 };
    Time now = { 14, 0 };
    Activity past = act(1, yesterday, 14, 0, 60, STATUS_PLANNED);
    Activity done = past, cancelled = past;
    done.status = STATUS_DONE;
    cancelled.status = STATUS_CANCELLED;
    Activity earlier = act(2, today, 13, 0, 30, STATUS_IN_PROGRESS);
    Activity future = act(3, today, 15, 0, 60, STATUS_PLANNED);
    Activity overnight = act(4, yesterday, 23, 0, 120, STATUS_PLANNED);

    CHECK("Passee + planifiee -> retard", isDelayed(&past, today, now));
    CHECK("Passee + terminee -> pas de retard", !isDelayed(&done, today, now));
    CHECK("Passee + annulee -> pas de retard", !isDelayed(&cancelled, today, now));
    CHECK("Fin passee aujourd'hui -> retard", isDelayed(&earlier, today, now));
    CHECK("Future -> pas de retard", !isDelayed(&future, today, now));
    CHECK("Veille pas finie a 00:30 -> pas de retard", !isDelayed(&overnight, today, (Time){ 0, 30 }));
    CHECK("Veille finie a 01:00, 02:00 -> retard", isDelayed(&overnight, today, (Time){ 2, 0 }));
}

/* Tests du tableau dynamique et du fichier */
static void test_list_and_file(void)
{
    printf("\n=== 4. Tableau dynamique & fichier ===\n");
    const char *file = "test_activities.txt";
    ActivityList l = {0};
    for (int i = 1; i <= 20; i++) addActivity(&l, act(0, (Date){ i, 1, 2026 }, 9, 0, 30, STATUS_PLANNED));
    CHECK("Realloc : 20 elements", l.count == 20 && l.capacity >= 20);
    CHECK("IDs auto-incrementes", l.items[0].id == 1 && l.items[19].id == 20);
    CHECK("ID deja pris remplace", addActivity(&l, act(3, (Date){ 1, 1, 2026 }, 10, 0, 30, 1)) == 21);

    l.items[0].description[0] = '\0';
    CHECK("Sauvegarde", saveActivities(&l, file));

    ActivityList r = {0};
    int ign;
    CHECK("Chargement 21 elements", loadActivities(&r, file, &ign) == 21 && ign == 0);
    CHECK("Contenu identique", strcmp(r.items[0].title, "T") == 0 && r.items[5].date.day == 6);
    CHECK("Description vide preservee", r.items[0].description[0] == '\0');
    CHECK("Dernier ID conserve", r.lastId == 21);
    CHECK("Suppression ID 1", removeActivity(&r, 1) && r.count == 20 && r.items[0].id == 2);
    CHECK("Suppression ID inexistant", !removeActivity(&r, 999));

    FILE *f = fopen(file, "w");
    fprintf(f, "#nextId=10\n"
               "1|1|Ligne valide|OK|10|12|2026|9|0|30|1|1\n"
               "2abc|1|ID corrompu||10|12|2026|9|0|30|1|1\n"
               "-3|1|ID negatif||10|12|2026|9|0|30|1|1\n"
               "4|1|Date impossible||31|2|2026|9|0|30|1|1\n"
               "5|1||Titre vide|10|12|2026|9|0|30|1|1\n"
               "6|1|Trop de champs||10|12|2026|9|0|30|1|1|9\n"
               "7|1|Pas assez|10|12|2026|9|0|30|1|1\n"
               "1|1|ID en double|X|11|12|2026|9|0|30|1|1\n"
               "8|1|ligne VALIDE|Doublon|10|12|2026|9|0|30|1|1\n");
    fclose(f);
    ActivityList c = {0};
    CHECK("Fichier corrompu : 1 ligne chargee, 8 ignorees",
          loadActivities(&c, file, &ign) == 1 && ign == 8 && c.lastId == 9);
    CHECK("Fichier absent : 0 sans erreur", loadActivities(&c, "absent.txt", &ign) == 0 && ign == 0);

    freeList(&l);
    freeList(&r);
    freeList(&c);
    remove(file);
}

/* Tests de detection des doublons */
static void test_duplicates(void)
{
    printf("\n=== 5. Doublons ===\n");
    ActivityList l = {0};
    Activity a = mk(0, 10, 9, STATUS_PLANNED);
    strcpy(a.title, "Reunion");
    a.id = addActivity(&l, a);
    Activity b = a;
    b.id = 0;
    strcpy(b.title, "REUNION");
    CHECK("Meme titre (casse ignoree), date et heure -> doublon", findDuplicate(&l, &b) != NULL);
    CHECK("Une activite n'est pas son propre doublon", findDuplicate(&l, &a) == NULL);
    b.start.hour = 10;
    CHECK("Heure differente -> pas de doublon", findDuplicate(&l, &b) == NULL);
    strcpy(b.title, "Autre");
    b.start.hour = 9;
    CHECK("Titre different -> pas de doublon", findDuplicate(&l, &b) == NULL);
    freeList(&l);
}

/* Tests de la pile undo */
static void test_undo(void)
{
    printf("\n=== 6. Pile (undo) ===\n");
    UndoNode *s = NULL, rec;
    CHECK("Pile vide : pop echoue", !undo_pop(&s, &rec));
    CHECK("Pile vide : count = 0", undo_count(s) == 0);

    Activity a = mk(1, 10, 9, STATUS_PLANNED), b = mk(2, 10, 10, STATUS_PLANNED), c = mk(3, 10, 11, STATUS_PLANNED);
    undo_push(&s, ACT_ADD, NULL, &a);
    undo_push(&s, ACT_ADD, NULL, &b);
    undo_push(&s, ACT_ADD, NULL, &c);
    CHECK("count = 3", undo_count(s) == 3);
    undo_pop(&s, &rec);
    CHECK("LIFO : ID 3 d'abord", rec.after.id == 3);
    undo_pop(&s, &rec);
    CHECK("LIFO : puis ID 2", rec.after.id == 2);
    undo_clear(&s);
    CHECK("Clear", s == NULL && undo_count(s) == 0);

    ActivityList l = {0};
    Activity x = mk(0, 12, 9, STATUS_PLANNED);
    x.id = addActivity(&l, x);
    undo_push(&s, ACT_ADD, NULL, &x);
    CHECK("Undo ADD retire l'activite", undo_last(&s, &l) == 1 && l.count == 0);

    x.id = addActivity(&l, x);
    undo_push(&s, ACT_DELETE, &x, NULL);
    removeActivity(&l, x.id);
    CHECK("Undo DELETE restaure avec le meme ID", undo_last(&s, &l) == 1 && findActivity(&l, x.id));

    Activity *t = findActivity(&l, x.id), before = *t;
    strcpy(t->title, "Modifie");
    undo_push(&s, ACT_MODIFY, &before, t);
    CHECK("Undo MODIFY restaure le titre",
          undo_last(&s, &l) == 1 && strcmp(findActivity(&l, x.id)->title, before.title) == 0);
    CHECK("Undo sur pile vide -> 0", undo_last(&s, &l) == 0);
    freeList(&l);
}

/* Tests de la file de rappels */
static void test_queue(void)
{
    printf("\n=== 7. File (rappels) ===\n");
    ReminderQueue q = {0};
    Activity out;
    CHECK("File vide : dequeue echoue", !dequeue(&q, &out));

    Activity a = mk(1, 10, 9, STATUS_PLANNED), b = mk(2, 10, 10, STATUS_PLANNED), c = mk(3, 10, 11, STATUS_PLANNED);
    enqueue(&q, &a);
    enqueue(&q, &b);
    enqueue(&q, &c);
    CHECK("count = 3", q.count == 3);
    dequeue(&q, &out);
    CHECK("FIFO : ID 1 d'abord", out.id == 1);
    dequeue(&q, &out);
    CHECK("FIFO : puis ID 2", out.id == 2);
    dequeue(&q, &out);
    CHECK("FIFO : puis ID 3", out.id == 3);
    CHECK("Vide : front/rear NULL", !q.front && !q.rear && q.count == 0);

    ActivityList l = {0};
    addActivity(&l, mk(1, 12, 14, STATUS_PLANNED));
    addActivity(&l, mk(2, 10, 9, STATUS_DONE));
    addActivity(&l, mk(3, 11, 8, STATUS_PLANNED));
    addActivity(&l, mk(4, 10, 7, STATUS_CANCELLED));
    addActivity(&l, mk(5, 10, 8, STATUS_IN_PROGRESS));
    CHECK("Build : 3 retenues sur 5", queue_build(&q, &l) == 3);
    dequeue(&q, &out);
    CHECK("Build : ID 5 d'abord", out.id == 5);
    dequeue(&q, &out);
    CHECK("Build : puis ID 3", out.id == 3);
    dequeue(&q, &out);
    CHECK("Build : puis ID 1", out.id == 1);

    enqueue(&q, &a);
    CHECK("Rebuild remplace l'ancienne file", queue_build(&q, &l) == 3);
    queue_clear(&q);
    CHECK("Clear", q.count == 0 && !q.front);
    freeList(&l);
}

/* Lance toutes les suites de tests */
int main(void)
{
    test_dates();
    test_conflicts();
    test_delays();
    test_list_and_file();
    test_duplicates();
    test_undo();
    test_queue();
    printf("\nRESULTATS : %d / %d tests reussis\n", passed, total);
    return passed != total;
}
