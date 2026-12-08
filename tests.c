#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "date_utils.h"
#include "activity.h"
#include "storage.h"
#include "undo.h"
#include "reminder.h"

static int testCount = 0;
static int passCount = 0;

#define RUN_TEST(name, expr) do { \
    testCount++; \
    if (expr) { \
        printf("  [PASS] %s\n", name); \
        passCount++; \
    } else { \
        printf("  [FAIL] %s (ligne %d)\n", name, __LINE__); \
    } \
} while(0)

static void test_date_utils(void)
{
    printf("\n=== 1. Tests Date & Time ===\n");
    RUN_TEST("2024 est bissextile", isLeapYear(2024) == 1);
    RUN_TEST("2025 n'est pas bissextile", isLeapYear(2025) == 0);
    RUN_TEST("2000 est bissextile (siecle div 400)", isLeapYear(2000) == 1);
    RUN_TEST("2100 n'est pas bissextile (siecle non div 400)", isLeapYear(2100) == 0);

    RUN_TEST("Fevrier 2024 = 29 jours", daysInMonth(2, 2024) == 29);
    RUN_TEST("Fevrier 2025 = 28 jours", daysInMonth(2, 2025) == 28);
    RUN_TEST("Avril = 30 jours", daysInMonth(4, 2026) == 30);

    Date dValide = { 31, 12, 2026 };
    Date dInvalide = { 31, 4, 2026 };
    RUN_TEST("31/12/2026 est valide", isValidDate(dValide) == 1);
    RUN_TEST("31/04/2026 est invalide", isValidDate(dInvalide) == 0);

    Time tValide = { 23, 59 };
    Time tInvalide = { 24, 0 };
    RUN_TEST("23:59 est valide", isValidTime(tValide) == 1);
    RUN_TEST("24:00 est invalide", isValidTime(tInvalide) == 0);

    Date d1 = { 10, 5, 2026 };
    Date d2 = { 12, 5, 2026 };
    RUN_TEST("compareDate d1 < d2", compareDate(d1, d2) < 0);
    RUN_TEST("isSameDate", isSameDate(d1, d1) == 1 && isSameDate(d1, d2) == 0);

    /* Test semaine : 07/12/2026 est un Lundi */
    Date lun = { 7, 12, 2026 };
    Date ven = { 11, 12, 2026 };
    Date lunSuiv = { 14, 12, 2026 };
    RUN_TEST("Vendredi est dans la meme semaine que Lundi", isDateInWeek(ven, lun) == 1);
    RUN_TEST("Lundi suivant hors semaine", isDateInWeek(lunSuiv, lun) == 0);
    Date badDate = { 31, 2, 2026 };
    RUN_TEST("isDateInWeek refuse une date invalide", isDateInWeek(badDate, lun) == 0);

    Date epoch = { 1, 1, 1970 };
    Date feb28 = { 28, 2, 2024 };
    Date mar1  = { 1, 3, 2024 };
    RUN_TEST("dateToSerial(01/01/1970) == 0", dateToSerial(epoch) == 0);
    RUN_TEST("Ecart 28/02/2024 -> 01/03/2024 = 2 jours (bissextile)",
             dateToSerial(mar1) - dateToSerial(feb28) == 2);
}

static void test_conflict_detection(void)
{
    printf("\n=== 2. Tests Detection de conflits ===\n");
    Date d = { 10, 5, 2026 };

    Activity a1 = {
        .id = 1, .type = TYPE_APPOINTMENT, .title = "Reunion A",
        .date = d, .start = { 10, 0 }, .duration = 60, /* 10:00 -> 11:00 */
        .status = STATUS_PLANNED
    };

    Activity a2 = {
        .id = 2, .type = TYPE_APPOINTMENT, .title = "Reunion B",
        .date = d, .start = { 10, 30 }, .duration = 45, /* 10:30 -> 11:15 (chevauche a1) */
        .status = STATUS_PLANNED
    };

    Activity a3_back_to_back = {
        .id = 3, .type = TYPE_APPOINTMENT, .title = "Reunion C",
        .date = d, .start = { 11, 0 }, .duration = 30, /* 11:00 -> 11:30 (consecutif, pas de conflit) */
        .status = STATUS_PLANNED
    };

    Activity a4_cancelled = {
        .id = 4, .type = TYPE_APPOINTMENT, .title = "Reunion Annulee",
        .date = d, .start = { 10, 0 }, .duration = 60,
        .status = STATUS_CANCELLED
    };

    Activity a5_other_day = {
        .id = 5, .type = TYPE_APPOINTMENT, .title = "Reunion Autre Jour",
        .date = { 11, 5, 2026 }, .start = { 10, 0 }, .duration = 60,
        .status = STATUS_PLANNED
    };

    /* Activites a cheval sur minuit */
    Activity lateNight = {
        .id = 6, .type = TYPE_APPOINTMENT, .title = "Soiree",
        .date = d, .start = { 23, 30 }, .duration = 120, /* 23:30 -> 01:30 le lendemain */
        .status = STATUS_PLANNED
    };
    Activity earlyNextDay = {
        .id = 7, .type = TYPE_APPOINTMENT, .title = "Petit dejeuner",
        .date = { 11, 5, 2026 }, .start = { 0, 30 }, .duration = 30,
        .status = STATUS_PLANNED
    };
    Activity endAtMidnight = {
        .id = 8, .type = TYPE_APPOINTMENT, .title = "Veillee",
        .date = d, .start = { 23, 0 }, .duration = 60, /* 23:00 -> 00:00 */
        .status = STATUS_PLANNED
    };
    Activity startAtMidnight = {
        .id = 9, .type = TYPE_APPOINTMENT, .title = "Early bird",
        .date = { 11, 5, 2026 }, .start = { 0, 0 }, .duration = 60,
        .status = STATUS_PLANNED
    };

    RUN_TEST("Chevauchement partiel -> Conflit", checkConflict(&a1, &a2) == 1);
    RUN_TEST("Consecutif (11:00 apres 10:00-11:00) -> Pas de conflit", checkConflict(&a1, &a3_back_to_back) == 0);
    RUN_TEST("Activite annulee -> Pas de conflit", checkConflict(&a1, &a4_cancelled) == 0);
    RUN_TEST("Date differente -> Pas de conflit", checkConflict(&a1, &a5_other_day) == 0);
    RUN_TEST("Meme activite avec elle-meme -> Pas de conflit", checkConflict(&a1, &a1) == 0);
    RUN_TEST("Activite a cheval sur minuit -> Conflit avec le lendemain", checkConflict(&lateNight, &earlyNextDay) == 1);
    RUN_TEST("Fin a minuit puis debut a minuit -> Pas de conflit", checkConflict(&endAtMidnight, &startAtMidnight) == 0);
}

static void test_delay_detection(void)
{
    printf("\n=== 3. Tests Detection des retards ===\n");
    Date today = { 7, 12, 2026 };
    Time now   = { 14, 0 };

    /* Terminee hier a 15:00 mais statut = PLANNED -> RETARD */
    Activity pastPlanned = {
        .id = 1, .date = { 6, 12, 2026 }, .start = { 14, 0 }, .duration = 60,
        .status = STATUS_PLANNED
    };
    RUN_TEST("Activite passee encore PLANNED -> RETARD", isActivityDelayed(&pastPlanned, today, now) == 1);

    /* Terminee hier mais statut = DONE -> PAS DE RETARD */
    Activity pastDone = pastPlanned;
    pastDone.status = STATUS_DONE;
    RUN_TEST("Activite passee terminee (DONE) -> PAS DE RETARD", isActivityDelayed(&pastDone, today, now) == 0);

    /* Terminee hier mais statut = CANCELLED -> PAS DE RETARD */
    Activity pastCancelled = pastPlanned;
    pastCancelled.status = STATUS_CANCELLED;
    RUN_TEST("Activite passee annulee (CANCELLED) -> PAS DE RETARD", isActivityDelayed(&pastCancelled, today, now) == 0);

    /* Aujourd'hui a 13:00 fini a 13:30 (now = 14:00) -> RETARD */
    Activity todayEarlier = {
        .id = 2, .date = today, .start = { 13, 0 }, .duration = 30,
        .status = STATUS_IN_PROGRESS
    };
    RUN_TEST("Activite aujourd'hui dont l'heure de fin est passee -> RETARD", isActivityDelayed(&todayEarlier, today, now) == 1);

    /* Aujourd'hui a 15:00 (futur) -> PAS DE RETARD */
    Activity todayFuture = {
        .id = 3, .date = today, .start = { 15, 0 }, .duration = 60,
        .status = STATUS_PLANNED
    };
    RUN_TEST("Activite future aujourd'hui -> PAS DE RETARD", isActivityDelayed(&todayFuture, today, now) == 0);

    /* Activite de la veille qui se termine a 01:00 aujourd'hui */
    Activity overnight = {
        .id = 4, .date = { 6, 12, 2026 }, .start = { 23, 0 }, .duration = 120,
        .status = STATUS_PLANNED
    };
    Time justAfterMidnight = { 0, 30 };
    Time twoAM = { 2, 0 };
    RUN_TEST("Activite de la veille pas encore finie a 00:30 -> PAS DE RETARD",
             isActivityDelayed(&overnight, today, justAfterMidnight) == 0);
    RUN_TEST("Activite de la veille finie a 01:00, il est 02:00 -> RETARD",
             isActivityDelayed(&overnight, today, twoAM) == 1);
}

static void test_dynamic_array_and_persistence(void)
{
    printf("\n=== 4. Tests Tableau Dynamique & Persistance Fichier ===\n");
    ActivityList *list = createActivityList(2);
    RUN_TEST("Creation liste capacite initiale 2", list != NULL && list->capacity == 2);

    /* Ajout de 5 activites pour declencher le realloc automatique */
    for (int i = 1; i <= 5; i++) {
        Activity a = {
            .id = 0,
            .type = TYPE_TASK,
            .title = "Tache test",
            .description = "Desc test",
            .date = { i, 1, 2026 },
            .start = { 9, 0 },
            .duration = 30,
            .priority = PRIORITY_MEDIUM,
            .status = STATUS_PLANNED
        };
        addActivity(list, a);
    }
    RUN_TEST("Capacite a grandi (realloc)", list->capacity >= 5 && list->count == 5);
    RUN_TEST("IDs auto-incrementes", list->items[0].id == 1 && list->items[4].id == 5);

    /* Description vide : doit survivre a la sauvegarde / au rechargement */
    list->items[0].description[0] = '\0';

    /* Sauvegarde dans test_activities.txt */
    const char *testFile = "test_activities.txt";
    int saved = saveActivitiesToFile(list, testFile);
    RUN_TEST("Sauvegarde fichier reussie", saved == 1);

    /* Rechargement dans une nouvelle liste */
    ActivityList *loadedList = createActivityList(4);
    int loaded = loadActivitiesFromFile(loadedList, testFile);
    RUN_TEST("Chargement 5 elements depuis le fichier", loaded == 5);
    RUN_TEST("Contenu identique apres reload", strcmp(loadedList->items[0].title, "Tache test") == 0);
    RUN_TEST("Description vide preservee", loadedList->items[0].description[0] == '\0');
    RUN_TEST("Prochain ID conserve apres rechargement", loadedList->nextId == 6);

    /* Suppression */
    int removed = removeActivity(loadedList, 1);
    RUN_TEST("Suppression element ID 1", removed == 1 && loadedList->count == 4);
    RUN_TEST("Element suivant deplace a l'indice 0", loadedList->items[0].id == 2);

    /* Fichier partiellement corrompu : seules les lignes valides doivent etre chargees */
    FILE *cf = fopen(testFile, "w");
    if (cf) {
        fprintf(cf, "#nextId=10\n");
        fprintf(cf, "1|1|Ligne valide|OK|10|12|2026|9|0|30|1|1\n");
        fprintf(cf, "2abc|1|ID corrompu||10|12|2026|9|0|30|1|1\n");
        fprintf(cf, "-3|1|ID negatif||10|12|2026|9|0|30|1|1\n");
        fprintf(cf, "4|1|Date impossible||31|2|2026|9|0|30|1|1\n");
        fprintf(cf, "5|1||Titre vide|10|12|2026|9|0|30|1|1\n");
        fclose(cf);
    }
    ActivityList *corruptList = createActivityList(4);
    int cLoaded = loadActivitiesFromFile(corruptList, testFile);
    RUN_TEST("Fichier corrompu : seule 1 ligne valide chargee",
             cLoaded == 1 && corruptList->count == 1 && corruptList->nextId == 10);
    freeActivityList(corruptList);

    /* Nettoyage */
    freeActivityList(list);
    freeActivityList(loadedList);
    remove(testFile);
}

static Activity makeActivity(int id, const char *title, int day, int hour, Status status)
{
    Activity a;
    memset(&a, 0, sizeof(a));
    a.id = id;
    a.type = TYPE_TASK;
    strncpy(a.title, title, TITLE_LEN - 1);
    a.date.day = day;
    a.date.month = 5;
    a.date.year = 2026;
    a.start.hour = hour;
    a.start.minute = 0;
    a.duration = 30;
    a.priority = PRIORITY_MEDIUM;
    a.status = status;
    return a;
}

static void test_undo_stack(void)
{
    printf("\n=== 5. Tests Pile (Undo) ===\n");

    UndoStack stack;
    UndoRecord record;

    undo_init(&stack);
    RUN_TEST("Pile vide : pop echoue", undo_pop(&stack, &record) == 0);
    RUN_TEST("Pile vide : count = 0", undo_count(&stack) == 0);

    Activity a = makeActivity(1, "A", 10, 9, STATUS_PLANNED);
    Activity b = makeActivity(2, "B", 10, 10, STATUS_PLANNED);
    Activity c = makeActivity(3, "C", 10, 11, STATUS_PLANNED);

    undo_push_add(&stack, &a);
    undo_push_add(&stack, &b);
    undo_push_add(&stack, &c);
    RUN_TEST("Pile : count = 3", undo_count(&stack) == 3);

    undo_pop(&stack, &record);
    RUN_TEST("LIFO : le dernier empile sort en premier (ID 3)", record.after.id == 3);
    undo_pop(&stack, &record);
    RUN_TEST("LIFO : puis ID 2", record.after.id == 2);

    undo_clear(&stack);
    RUN_TEST("Pile videe : count = 0", undo_count(&stack) == 0);
    undo_clear(&stack);
    RUN_TEST("Double clear sans plantage", undo_count(&stack) == 0);

    /* --- Integration : annulation d'un ajout --- */
    ActivityList *list = createActivityList(4);
    Activity added = makeActivity(0, "Ajout", 12, 9, STATUS_PLANNED);
    int newId = addActivity(list, added);
    added.id = newId;
    undo_push_add(&stack, &added);
    RUN_TEST("Undo ADD : l'activite est retiree", undo_last(&stack, list) == 1 && list->count == 0);

    /* --- Integration : annulation d'une suppression --- */
    added.id = 0;
    newId = addActivity(list, added);
    Activity deleted = *findActivityById(list, newId);
    undo_push_delete(&stack, &deleted);
    removeActivity(list, newId);
    RUN_TEST("Undo DELETE : l'activite est restauree",
             undo_last(&stack, list) == 1 &&
             findActivityById(list, deleted.id) != NULL);

    /* --- Integration : annulation d'une modification --- */
    Activity *target = findActivityById(list, deleted.id);
    Activity before = *target;
    strcpy(target->title, "Titre modifie");
    Activity after = *target;
    undo_push_modify(&stack, &before, &after);
    RUN_TEST("Undo MODIFY : le titre precedent est restaure",
             undo_last(&stack, list) == 1 &&
             strcmp(findActivityById(list, before.id)->title, before.title) == 0);

    RUN_TEST("Undo sur pile vide retourne 0", undo_last(&stack, list) == 0);

    freeActivityList(list);
    undo_clear(&stack);
}

static void test_reminder_queue(void)
{
    printf("\n=== 6. Tests File (Rappels FIFO) ===\n");

    ReminderQueue queue;
    Activity out;

    reminder_queue_init(&queue);
    RUN_TEST("File vide : dequeue echoue", reminder_dequeue(&queue, &out) == 0);
    RUN_TEST("File vide : count = 0", reminder_queue_count(&queue) == 0);

    Activity a = makeActivity(1, "Un", 10, 9, STATUS_PLANNED);
    Activity b = makeActivity(2, "Deux", 10, 10, STATUS_PLANNED);
    Activity c = makeActivity(3, "Trois", 10, 11, STATUS_PLANNED);

    reminder_enqueue(&queue, &a);
    reminder_enqueue(&queue, &b);
    reminder_enqueue(&queue, &c);
    RUN_TEST("File : count = 3", reminder_queue_count(&queue) == 3);

    reminder_dequeue(&queue, &out);
    RUN_TEST("FIFO : le premier entre sort en premier (ID 1)", out.id == 1);
    reminder_dequeue(&queue, &out);
    RUN_TEST("FIFO : puis ID 2", out.id == 2);
    reminder_dequeue(&queue, &out);
    RUN_TEST("FIFO : puis ID 3", out.id == 3);
    RUN_TEST("File vide : front et rear remis a NULL",
             queue.front == NULL && queue.rear == NULL && queue.count == 0);

    /* --- Construction : tri chronologique + exclusion des terminees/annulees --- */
    ActivityList *list = createActivityList(8);
    addActivity(list, makeActivity(1, "Jour 12", 12, 14, STATUS_PLANNED));
    addActivity(list, makeActivity(2, "Terminee", 10, 9, STATUS_DONE));
    addActivity(list, makeActivity(3, "Jour 11", 11, 8, STATUS_PLANNED));
    addActivity(list, makeActivity(4, "Annulee", 10, 7, STATUS_CANCELLED));
    addActivity(list, makeActivity(5, "Jour 10", 10, 8, STATUS_IN_PROGRESS));

    int built = reminder_queue_build(&queue, list);
    RUN_TEST("Build : 3 activites retenues sur 5", built == 3);
    RUN_TEST("Build : count = 3", reminder_queue_count(&queue) == 3);

    reminder_dequeue(&queue, &out);
    RUN_TEST("Build : la plus ancienne d'abord (10/05 08:00, ID 5)", out.id == 5);
    reminder_dequeue(&queue, &out);
    RUN_TEST("Build : puis 11/05 (ID 3)", out.id == 3);
    reminder_dequeue(&queue, &out);
    RUN_TEST("Build : puis 12/05 (ID 1)", out.id == 1);

    /* Un rebuild doit vider l'ancienne file. */
    reminder_enqueue(&queue, &a);
    reminder_queue_build(&queue, list);
    RUN_TEST("Rebuild : l'ancienne file est remplacee", reminder_queue_count(&queue) == 3);

    reminder_queue_clear(&queue);
    RUN_TEST("File videe : count = 0", reminder_queue_count(&queue) == 0);

    freeActivityList(list);
}

int main(void)
{
    printf("====================================================\n");
    printf("       EXECUTION DE LA SUITE DE TESTS UNITAIRES     \n");
    printf("====================================================\n");

    test_date_utils();
    test_conflict_detection();
    test_delay_detection();
    test_dynamic_array_and_persistence();
    test_undo_stack();
    test_reminder_queue();

    printf("\n====================================================\n");
    printf(" RESULTATS : %d / %d tests reussis (%.1f%%)\n",
           passCount, testCount, (passCount * 100.0) / testCount);
    printf("====================================================\n");

    return (passCount == testCount) ? 0 : 1;
}
