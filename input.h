#ifndef INPUT_H
#define INPUT_H

#include "date.h"

/* Saisies controlees (fgets + sscanf, jamais de debordement de tampon). */
void readLine(const char *prompt, char *buf, int len);
int  readInt(const char *prompt, int min, int max);
void readText(const char *prompt, char *buf, int len, int allowEmpty);   /* refuse '|' */
Date readDate(void);
Time readTime(void);

#endif
