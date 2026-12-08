@echo off
setlocal

gcc -Wall -Wextra -std=c11 -O2 main_simple.c activity.c date_utils.c storage.c undo.c reminder.c -o planificateur.exe
if errorlevel 1 (
    echo.
    echo Echec de la compilation.
    exit /b 1
)

echo Compilation reussie : planificateur.exe
echo Lancez l'application avec : planificateur.exe
endlocal
