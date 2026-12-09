#ifndef UI_H
#define UI_H

/* Interface console en couleurs (sequences ANSI, 256 couleurs).
   Toutes les couleurs reviennent au theme (texte clair sur fond bleu nuit) avec THEME. */

#define UI_W 78                                    /* largeur de l'ecran */

#define THEME    "\033[0;38;5;253;48;5;17m"        /* texte clair, fond bleu nuit */
#define C_BAND   "\033[1;38;5;231;48;5;25m"        /* bandeau de titre */
#define C_KEY    "\033[1;38;5;17;48;5;117m"        /* touche de menu */
#define C_BORDER "\033[22;38;5;61m"
#define C_TITLE  "\033[1;38;5;87m"
#define C_ACCENT "\033[1;38;5;117m"
#define C_DIM    "\033[22;38;5;103m"
#define C_OK     "\033[1;38;5;84m"
#define C_WARN   "\033[1;38;5;221m"
#define C_ERR    "\033[1;38;5;203m"
#define C_ORANGE "\033[1;38;5;215m"
#define C_TASK   "\033[1;38;5;177m"
#define C_APPT   "\033[1;38;5;80m"

void ui_init(void);                 /* UTF-8, couleurs, fond */
void ui_end(void);                  /* restaure le terminal */
void ui_clear(void);                /* efface l'ecran */

int  ui_width(const char *s);       /* largeur visible (ignore les couleurs, compte l'UTF-8) */
void ui_pad(const char *s, int w);  /* affiche s sur exactement w colonnes (coupe avec ...) */
void ui_repeat(const char *s, int n);  /* repete un texte n fois */

void ui_band(const char *left, const char *right);   /* bandeau colore pleine largeur */
void ui_section(const char *title);                  /* titre de section souligne */
void ui_box_top(const char *title);                  /* haut de boite */
void ui_box_row(const char *fmt, ...);               /* ligne de boite */
void ui_box_bottom(void);                            /* bas de boite */
void ui_bar(int value, int max, int width, const char *color);  /* barre de progression */

void ui_ok(const char *fmt, ...);    /* message de succes */
void ui_warn(const char *fmt, ...);  /* message d'avertissement */
void ui_err(const char *fmt, ...);   /* message d'erreur */
void ui_pause(void);                 /* attend Entree */

#endif
