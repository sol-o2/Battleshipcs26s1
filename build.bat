@echo off
setlocal
cd /d "%~dp0"

gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src/main.c src/server.c src/http.c src/game.c src/board.c src/ai.c src/render.c src/util.c -o battleship.exe -lws2_32
if errorlevel 1 exit /b 1

echo Battleship compiled successfully.
endlocal
