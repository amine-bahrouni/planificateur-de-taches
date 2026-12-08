# Planificateur de tâches et de rendez-vous

Application console en C (sujet 09) pour organiser ses tâches et rendez-vous,
repérer les retards et les conflits d'horaires.

## Exécution

Prérequis : GCC (MSYS2 / MinGW).

```bat
build.bat            :: compile
planificateur.exe    :: lance l'application
build.bat test       :: lance les 70 tests
```

## Fonctionnalités

**Obligatoires** : ajout (tâche ou rendez-vous), date / heure / durée / priorité / état,
consultation (jour, semaine, mois, état, priorité), modification, suppression,
suivi de l'état, détection des retards et des conflits.

**Complémentaires** : annulation de la dernière action, rappels chronologiques, statistiques.

## Structures de données

| Structure | Rôle | Pourquoi |
|---|---|---|
| Tableau dynamique | stocker les activités | accès direct, tri, sauvegarde simple |
| Pile (liste chaînée) | annulation (undo) | la dernière action est annulée en premier |
| File (liste chaînée) | rappels | l'activité la plus proche passe en premier |

## Fichiers

| Fichier | Rôle |
|---|---|
| `activity` | activités, retards, conflits, doublons |
| `date` | dates et heures |
| `storage` | sauvegarde dans `activities.txt` |
| `undo` | pile |
| `reminder` | file |
| `input`, `ui`, `view`, `main.c` | saisies, couleurs, affichage, menu |
| `tests.c` | tests unitaires |
| `activities.txt` | données (fichier texte, un champ par `\|`) |

Contrôles : saisies vérifiées, doublons refusés, conflits signalés, lignes de fichier
invalides ignorées, mémoire libérée.
