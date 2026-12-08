# Planificateur de tâches et de rendez-vous

Application console en **C** jouant le rôle d'un assistant personnel : gestion de tâches et de
rendez-vous, consultation par période, suivi de l'avancement, détection des retards et des
conflits de planification.

---

## 1. Fonctionnalités

| Module du cahier des charges | Réalisation |
|---|---|
| Gestion des tâches et des rendez-vous | Menu `1`, types `Tache` / `Rendez-vous`, CRUD complet |
| Gestion des informations de planification | Date, heure de début, durée, priorité et état, saisis et validés |
| Consultation selon différentes périodes | Aujourd'hui, cette semaine, ce mois, période personnalisée, toutes, par statut, par priorité, recherche par titre |
| Modification et suppression | Menu `3` (modification champ par champ) et `4` (suppression avec confirmation) |
| Suivi de l'avancement | Menu `5` : Planifiée → En cours → Terminée / Annulée + statistiques (menu `7`) |
| Détection des retards et conflits | Menu `6` + avertissement automatique à la création et au démarrage |
| Annulation (pile LIFO) | Menu `8` : annule le dernier ajout, modification, changement d'état ou suppression |
| Rappels (file FIFO) | Menu `9` : traite les activités à venir dans l'ordre chronologique |

### Détails

- **Ajout** : contrôle immédiat des chevauchements ; l'utilisateur peut corriger ou forcer.
- **Consultation** : tri chronologique automatique (date puis heure) ; filtre par période personnalisée.
- **Persistance** : sauvegarde dans `activities.txt`, rechargement au démarrage.
- **Statistiques** : répartition tâches / rendez-vous, états, priorités, taux de réussite.
- **Alertes au démarrage** : nombre d'activités en retard et de conflits détectés.
- **Undo** : chaque action (ajout, modification, suppression) est empilée ; `8` la défait.
- **Rappels** : file reconstruite à la demande, sans les activités terminées ou annulées.

---

## 2. Compilation et exécution

Prérequis : **GCC** (MSYS2/MinGW) dans le `PATH`.

### Méthode la plus simple (Windows)

```bat
build.bat
planificateur.exe
```

### Ligne de commande

```bat
gcc -Wall -Wextra -std=c11 -O2 main_simple.c activity.c date_utils.c storage.c undo.c reminder.c -o planificateur.exe
planificateur.exe
```

### Avec `make` (si installé)

```bat
make
make test
```
*Le `Makefile` compile `main_simple.c` + modules, et `tests.c` + modules.*

`-Wall -Wextra -Wpedantic` : le projet compile **sans aucun avertissement**.

---

## 3. Tests

```bat
run_tests.bat
```

Ou :

```bat
gcc -Wall -Wextra -Wpedantic -std=c11 tests.c activity.c date_utils.c storage.c undo.c reminder.c -o tests.exe
tests.exe
```

**Résultat actuel : 68 / 68 tests réussis (100 %).**

Cas couverts :

- années bissextiles, y compris siècles (2000 oui, 2100 non) ;
- dates impossibles (31/04, 30/02) et heures invalides (24:00) ;
- comparaisons et conversion date → numéro de jour ;
- semaine et mois ;
- conflits : chevauchement partiel, activités consécutives (pas de conflit), activité annulée,
  date différente, activité avec elle-même ;
- **activités à cheval sur minuit** (23:30 → 01:30 en conflit avec 00:30 le lendemain) ;
- retards : passé + planifiée = retard ; terminée/annulée = pas de retard ; futur = pas de retard ;
- retard d'une activité de la veille qui se termine après minuit ;
- tableau dynamique (`realloc`) et identifiants auto-incrémentés ;
- sauvegarde / rechargement, y compris **description vide** et suppression d'un élément ;
- **pile** : pop sur pile vide, ordre LIFO, clear, annulation d'un ajout / d'une suppression /
  d'une modification ;
- **file** : dequeue sur file vide, ordre FIFO, remise à `NULL` de `rear` au dernier élément,
  reconstruction triée en excluant les activités terminées et annulées.

---

## 4. Architecture

| Fichier | Rôle |
|---|---|
| `date_utils.h/.c` | Types `Date`/`Time`, validation, comparaisons, numéro de jour, semaine/mois, horloge système |
| `activity.h/.c` | Types `Activity`, enums, tableau dynamique, ajout/suppression/recherche, tri, retard, conflit |
| `storage.h/.c` | Sauvegarde et chargement texte, validation des lignes lues |
| `undo.h/.c` | Pile LIFO (`UndoStack`) et application des actions inverses |
| `reminder.h/.c` | File FIFO (`ReminderQueue`) et construction triée des rappels |
| `main_simple.c` | Point d'entrée, menu interactif, saisies, affichage, boucle principale |
| `tests.c` | Suite de tests unitaires sans framework externe |
| `build.bat` / `run_tests.bat` | Compilation / tests sous Windows |
| `Makefile` | Équivalent pour `make` |

### Modèle de données

```c
typedef struct {
    int id;
    ActivityType type;        // TASK | APPOINTMENT
    char title[100];
    char description[256];
    Date date;                // day, month, year
    Time start;               // hour, minute
    int duration;             // minutes (1 à 1440)
    Priority priority;        // LOW | MEDIUM | HIGH
    Status status;            // PLANNED | IN_PROGRESS | DONE | CANCELLED
} Activity;
```

Liste en mémoire : `ActivityList` (tableau dynamique, capacité doublée par `realloc`).

### Structures de données

| Structure | Type | Rôle | Justification |
|---|---|---|---|
| `ActivityList` | tableau dynamique | stockage principal | accès direct par ID, filtres, `qsort`, sérialisation simple |
| `UndoStack` | liste chaînée, **LIFO** | historique des actions | la dernière action doit être annulée en premier |
| `ReminderQueue` | liste chaînée, **FIFO** | rappels à traiter | l'activité la plus proche doit être traitée en premier |

**Pile (undo).** Chaque action pousse un `UndoRecord` :

- `ACT_ADD` : `after` = activité ajoutée → l'annulation la supprime ;
- `ACT_DELETE` : `before` = activité supprimée → l'annulation la réinsère avec son ID ;
- `ACT_MODIFY` : `before` + `after` → l'annulation restaure `before`.

L'undo ne pousse **jamais** sur la pile, sinon l'annulation s'enregistrerait elle-même.
L'historique est en mémoire : il est vidé proprement à la sortie (`undo_clear`).

**File (rappels).** `reminder_queue_build` recopie les activités non terminées et non annulées,
les trie par date/heure, puis les enfile. La file est reconstruite à chaque ouverture du menu
`9`, donc elle ne devient jamais obsolète après une modification. Les activités planifiées
déjà échues (en retard) restent dans la file et passent en premier. `reminder_dequeue` remet
`rear` à `NULL` quand le dernier élément est retiré, et `reminder_queue_clear` libère tous les
nœuds.

---

## 5. Format du fichier `activities.txt`

La première ligne est une métadonnée qui conserve le prochain identifiant (pour ne jamais
réutiliser un ID supprimé) :

```
#nextId=4
```

Puis une activité par ligne, champs séparés par `|` :

```
id|type|titre|description|jour|mois|annee|heure|minute|duree|priorite|etat
```

Exemple :

```
#nextId=3
1|1|Acheter du pain|Boulangerie|10|12|2026|9|0|60|2|1
```

- `type` : 1 = tâche, 2 = rendez-vous
- `priorite` : 1 = basse, 2 = moyenne, 3 = haute
- `etat` : 1 = planifiée, 2 = en cours, 3 = terminée, 4 = annulée

Le caractère `|` est interdit dans les titres et descriptions. Les lignes corrompues sont
ignorées au chargement (date/heure/durée/enumérations invalides).

---

## 6. Règles métier

### Retard

Une activité est **en retard** si :

```
fin (date + heure de début + durée) < maintenant
ET état ≠ Terminée
ET état ≠ Annulée
```

Le retard n'est **pas stocké** : il est recalculé à partir de l'horloge système. Une activité
terminée ne peut donc jamais être en retard.

### Conflit

Deux activités non annulées sont en conflit si leurs intervalles se chevauchent :

```
débutA < finB  ET  débutB < finA
```

- Deux activités **consécutives** (10:00–11:00 puis 11:00–11:30) ne sont **pas** en conflit.
- Une activité **annulée** est ignorée.
- Le calcul se fait en minutes absolues : une activité de 23:30 durant 2 h est bien en conflit
  avec une activité à 00:30 le lendemain.
- Une activité ne peut pas entrer en conflit avec elle-même (utile lors d'une modification).

### Autres choix

- Dates acceptées : du 01/01/1900 au 31/12/2100.
- Durée : 1 à 1440 minutes.
- Une description vide est autorisée.
- L'identifiant est auto-incrémenté et n'est jamais réutilisé après suppression.
- La recherche par titre est insensible à la casse.

---

## 7. Utilisation

```
1. Ajouter une activite
2. Consulter les activites
3. Modifier une activite
4. Supprimer une activite
5. Suivi de l'avancement
6. Detection des retards et conflits
7. Statistiques et bilan
8. Annuler la derniere action (pile LIFO)
9. File des rappels (traitement FIFO)
0. Sauvegarder et quitter
```

Saisies :

- date : `JJ MM AAAA` (ex. `25 12 2026`) ;
- heure : `HH MM` (ex. `14 30`) ;
- durée : nombre de minutes.
- période personnalisée : deux dates `JJ MM AAAA` (ex. `10 12 2026` puis `20 12 2026`).

Les données sont sauvegardées après chaque ajout, modification, suppression, changement
d'état ou annulation, ainsi qu'à la sortie.

Le menu `8` indique entre parenthèses le nombre d'actions annulables. Le menu `9` affiche les
rappels un par un ; `Entrée` passe au suivant, `q` arrête le traitement (la file est alors
vidée proprement).

---

## 8. Points techniques à savoir défendre

1. **Validation des dates** : `isLeapYear` + `daysInMonth` ; un 29/02 n'est accepté que si
   l'année est bissextile (règle des siècles comprise).
2. **Comparaisons** : `compareDate` / `compareTime` renvoient `-1`, `0` ou `1`, ce qui permet
   le tri, les filtres et les tests d'antériorité sans dupliquer la logique.
3. **Minutes absolues** : `dateToSerial(date) * 1440 + heure` permet des comparaisons fiables,
   y compris entre deux jours et pour les activités qui passent minuit.
4. **Tableau dynamique** : capacité initiale, doublement par `realloc`, libération par
   `freeActivityList` (pas de fuite mémoire).
5. **Saisies sûres** : `fgets` + `sscanf` contrôlé, jamais de `scanf("%s")` ; les débordements
   de tampon sont évités.
6. **Persistance robuste** : parsing par découpage manuel (champs vides conservés), validation
   de chaque ligne, fichier absent géré sans erreur.
7. **Séparation des responsabilités** : logique métier (`activity.c`) indépendante de
   l'affichage (`ui.c`), ce qui rend le code testable.
8. **Pile LIFO** : `undo_push` en tête, `undo_pop` en tête, `undo_clear` libère tous les nœuds.
   L'annulation applique l'opération inverse sans réempiler l'undo.
9. **File FIFO** : `front`/`rear`, enqueue en queue, dequeue en tête ; `rear = NULL` quand le
   dernier élément part. Le `build` repart d'une copie triée et filtrée, donc aucun état
   obsolète.

### Questions possibles en soutenance

- *Pourquoi le retard n'est-il pas un état ?* Parce qu'il est dérivé de la date courante ;
  le stocker créerait des incohérences (une activité terminée mais « en retard »).
- *Pourquoi `duration` plutôt qu'une heure de fin ?* Une seule valeur à saisir, calcul d'end
  trivial, et les chevauchements se comparent en minutes.
- *Comment gérez-vous deux activités qui se suivent ?* L'inégalité est stricte
  (`débutB < finA`), donc 11:00 après 10:00–11:00 n'est pas un conflit.
- *Que se passe-t-il si le fichier est corrompu ?* La ligne invalide est ignorée, le reste est
  chargé ; le programme ne plante pas.
- *Où sont libérées les allocations ?* `freeActivityList` libère le tableau puis la structure,
  appelée à la sortie ; les sous-listes des filtres sont libérées après affichage, et
  `undo_clear` / `reminder_queue_clear` libèrent les nœuds.
- *Pourquoi une pile pour l'undo ?* Parce que la dernière action est celle qu'on veut défaire
  en premier : c'est exactement le comportement LIFO.
- *Pourquoi une file pour les rappels ?* Parce que le rappel le plus proche doit être traité
  avant les suivants : FIFO, après un tri chronologique à la construction.
- *Pourquoi ne pas empiler l'undo lui-même ?* Cela créerait une boucle d'annulations :
  annuler une annulation. `undo_last` modifie la liste directement, sans `undo_push`.

---

## 9. Limites et améliorations possibles

- Interface console uniquement (pas de GUI).
- Une seule sauvegarde locale, pas de comptes utilisateurs.
- Durée limitée à 24 h ; pas de tâches récurrentes.
- Recherche sur le titre seulement (pas encore sur la description).
- L'historique d'annulation est en mémoire : il est perdu à la fermeture.
- Les rappels sont affichés dans la console (pas de notification système).
- On pourrait ajouter : export CSV/ICS, tri par priorité, édition groupée,
  tests de charge, coloration de la console.

---

## 10. Nettoyage

```bat
del /Q *.o planificateur.exe tests.exe activities.txt
```
*(Les fichiers sources `.c/.h`, `build.bat`, `run_tests.bat`, `Makefile`, `README.md` sont conservés.)*

ou avec `make clean` (si `make` installé).
