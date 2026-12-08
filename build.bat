@echo off
rem build.bat       -> compile planificateur.exe
rem build.bat test  -> compile et lance les tests unitaires
set FLAGS=-Wall -Wextra -Wpedantic -std=c11 -O2
set MODULES=date.c activity.c storage.c undo.c reminder.c

if /i "%1"=="test" (
    gcc %FLAGS% tests.c %MODULES% -o tests.exe && .\tests.exe
) else (
    gcc %FLAGS% main.c ui.c view.c input.c %MODULES% -o planificateur.exe && echo Compilation reussie : planificateur.exe
)
