#include "ui.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

void ui_init(void)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (GetConsoleMode(h, &mode)) SetConsoleMode(h, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleTitleA("Planificateur de taches et de rendez-vous");
#endif
    ui_clear();
}

void ui_end(void)
{
    printf("\033[0m\033[2J\033[H");
    fflush(stdout);
}

/* Efface l'ecran avec la couleur de fond du theme. */
void ui_clear(void)
{
    printf(THEME "\033[2J\033[3J\033[H");
}

static int isCont(char c) { return ((unsigned char)c & 0xC0) == 0x80; }   /* octet de suite UTF-8 */

int ui_width(const char *s)
{
    int w = 0;
    while (*s) {
        if (*s == '\033') {                       /* sequence de couleur : invisible */
            while (*s && *s != 'm') s++;
            if (*s) s++;
            continue;
        }
        if (!isCont(*s)) w++;
        s++;
    }
    return w;
}

void ui_pad(const char *s, int w)
{
    int n = ui_width(s);
    if (n <= w) {
        fputs(s, stdout);
        printf("%*s", w - n, "");
        return;
    }
    int vis = 0;
    while (*s) {
        if (*s == '\033') {
            const char *e = s;
            while (*e && *e != 'm') e++;
            if (*e) e++;
            fwrite(s, 1, (size_t)(e - s), stdout);
            s = e;
            continue;
        }
        if (vis == w - 1) break;
        vis++;
        putchar(*s++);
        while (isCont(*s)) putchar(*s++);
    }
    fputs("…", stdout);
}

void ui_repeat(const char *s, int n)
{
    while (n-- > 0) fputs(s, stdout);
}

void ui_band(const char *left, const char *right)
{
    int space = UI_W - 4 - ui_width(left) - ui_width(right);
    printf(C_BAND "  %s", left);
    printf("%*s", space > 1 ? space : 1, "");
    printf("%s  " THEME "\n", right);
}

void ui_section(const char *title)
{
    printf("\n  " C_TITLE "▌ %s" THEME "\n  " C_BORDER, title);
    ui_repeat("─", UI_W - 4);
    printf(THEME "\n");
}

void ui_box_top(const char *title)
{
    printf("  " C_BORDER "╭─ " C_TITLE "%s " C_BORDER, title);
    ui_repeat("─", UI_W - 7 - ui_width(title));
    printf("╮" THEME "\n");
}

void ui_box_row(const char *fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    printf("  " C_BORDER "│" THEME " ");
    ui_pad(buf, UI_W - 6);
    printf(THEME " " C_BORDER "│" THEME "\n");
}

void ui_box_bottom(void)
{
    printf("  " C_BORDER "╰");
    ui_repeat("─", UI_W - 4);
    printf("╯" THEME "\n");
}

void ui_bar(int value, int max, int width, const char *color)
{
    int full = max > 0 ? (value * width + max / 2) / max : 0;
    printf("%s", color);
    ui_repeat("█", full);
    printf(C_BORDER);
    ui_repeat("░", width - full);
    printf(THEME);
}

static void message(const char *color, const char *icon, const char *fmt, va_list ap)
{
    printf("  %s%s ", color, icon);
    vprintf(fmt, ap);
    printf(THEME "\n");
}

void ui_ok(const char *fmt, ...)   { va_list ap; va_start(ap, fmt); message(C_OK, "✔", fmt, ap); va_end(ap); }
void ui_warn(const char *fmt, ...) { va_list ap; va_start(ap, fmt); message(C_WARN, "⚠", fmt, ap); va_end(ap); }
void ui_err(const char *fmt, ...)  { va_list ap; va_start(ap, fmt); message(C_ERR, "✖", fmt, ap); va_end(ap); }

void ui_pause(void)
{
    char line[16];
    printf("\n  " C_DIM "Appuyez sur Entrée pour revenir au menu…" THEME);
    if (fgets(line, sizeof line, stdin) && !strchr(line, '\n')) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
    }
}
