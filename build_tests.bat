@echo off
setlocal
cd /d "%~dp0"

gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude tests/test_game.c src/game.c src/board.c src/ai.c src/http.c src/render.c src/util.c -o test_game.exe
if errorlevel 1 exit /b 1

test_game.exe
if errorlevel 1 exit /b 1

echo Battleship tests passed.
endlocal
