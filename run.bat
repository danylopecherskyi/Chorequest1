@echo off
chcp 65001 >nul
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
cd /d "%~dp0"
if not exist chorequest.exe (
  echo Спочатку збери: g++ -std=c++17 -I include src\*.cpp -o chorequest.exe
  pause
  exit /b 1
)
chorequest.exe
pause
