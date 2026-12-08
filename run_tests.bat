@echo off
setlocal

gcc -Wall -Wextra -Wpedantic -std=c11 -O2 tests.c activity.c date_utils.c storage.c undo.c reminder.c -o tests.exe
if errorlevel 1 (
    echo.
    echo Echec de la compilation des tests.
    exit /b 1
)

tests.exe
endlocal
