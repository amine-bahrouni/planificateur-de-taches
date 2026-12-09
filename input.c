/* input.c : saisies utilisateur securisees
   fgets + sscanf, jamais de scanf brut. Valide entiers, textes (interdit '|'),
   dates et heures avec retry jusqu'a entree valide. */
#include "input.h"
#include "ui.h"
#include <stdio.h>
#include <string.h>

/* Lit une ligne au clavier (fgets securise) */
void readLine(const char *prompt, char *buf, int len)
{
    printf("  " C_ACCENT "›" THEME " %s" C_TITLE, prompt);
    if (!fgets(buf, len, stdin)) buf[0] = '\0';
    else if (!strchr(buf, '\n')) {            /* ligne trop longue : on vide le reste */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
    }
    printf(THEME);
    buf[strcspn(buf, "\r\n")] = '\0';
}

/* Lit un entier dans un intervalle [min, max] */
int readInt(const char *prompt, int min, int max)
{
    char line[64], extra;
    int v;
    for (;;) {
        readLine(prompt, line, sizeof line);
        if (feof(stdin)) return min;
        if (sscanf(line, "%d %c", &v, &extra) == 1 && v >= min && v <= max) return v;
        ui_err("Entrez un nombre entre %d et %d.", min, max);
    }
}

/* Lit un texte, refuse '|' et champ vide si interdit */
void readText(const char *prompt, char *buf, int len, int allowEmpty)
{
    for (;;) {
        readLine(prompt, buf, len);
        if (feof(stdin)) return;
        if (strchr(buf, '|')) ui_err("Le caractère '|' est interdit.");
        else if (!buf[0] && !allowEmpty) ui_err("Ce champ ne peut pas être vide.");
        else return;
    }
}

/* Lit une date valide (JJ MM AAAA) */
Date readDate(void)
{
    char line[64];
    Date d;
    Time t;
    for (;;) {
        readLine("Date " C_DIM "(JJ MM AAAA)" THEME " : ", line, sizeof line);
        if (feof(stdin)) { getNow(&d, &t); return d; }
        if (sscanf(line, "%d %d %d", &d.day, &d.month, &d.year) == 3 && isValidDate(d)) return d;
        ui_err("Date invalide (exemple : 25 12 2026).");
    }
}

/* Lit une heure valide (HH MM) */
Time readTime(void)
{
    char line[64];
    Date d;
    Time t;
    for (;;) {
        readLine("Heure de début " C_DIM "(HH MM)" THEME " : ", line, sizeof line);
        if (feof(stdin)) { getNow(&d, &t); return t; }
        if (sscanf(line, "%d %d", &t.hour, &t.minute) == 2 && isValidTime(t)) return t;
        ui_err("Heure invalide (heures 0-23, minutes 0-59).");
    }
}
