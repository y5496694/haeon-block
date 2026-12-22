@echo off
setlocal
cd /d "%~dp0"
set CRAFT_PORT=8757
if exist HaeonCraft.exe (
    start "Haeon Craft" "%~dp0HaeonCraft.exe"
) else (
    start "Haeon Craft" python -X utf8 -I -B service.py --local
)
timeout /t 2 /nobreak >nul
start "" http://127.0.0.1:8757/haeon-craft/
