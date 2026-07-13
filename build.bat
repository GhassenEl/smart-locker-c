@echo off
setlocal
cd /d "%~dp0"
where gcc >nul 2>&1
if errorlevel 1 (
  echo gcc introuvable. Installez MinGW-w64.
  exit /b 1
)
gcc -std=c11 -Wall -Wextra -O2 -Iinclude src/main.c src/sensors.c src/locker.c src/alert.c -o smart_locker.exe
if errorlevel 1 exit /b 1
echo Build OK: smart_locker.exe
smart_locker.exe %*
