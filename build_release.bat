@echo off
setlocal EnableExtensions
cd /d "%~dp0"

rem ============================================================
rem  ChoreQuest - one-click Release build + portable folder
rem  Result:  dist\ChoreQuest\ChoreQuest.exe  (+ all needed DLLs)
rem           dist\ChoreQuest.zip              (to share with friends)
rem
rem  Requirements: Qt 6 (MinGW 64-bit kit) installed with Qt Creator.
rem  If auto-detect fails, uncomment and edit these two lines:
rem ============================================================
rem set "QT_ROOT=C:\Qt\6.12.0\mingw_64"
rem set "MINGW_DIR=C:\Qt\Tools\mingw1310_64"

for %%R in (C:\Qt D:\Qt E:\Qt) do (
    if not defined QT_ROOT (
        for /d %%V in ("%%R\6.*") do (
            if exist "%%~fV\mingw_64\bin\windeployqt.exe" set "QT_ROOT=%%~fV\mingw_64"
        )
    )
    if not defined MINGW_DIR (
        for /d %%M in ("%%R\Tools\mingw*_64") do set "MINGW_DIR=%%~fM"
    )
    if exist "%%R\Tools\CMake_64\bin\cmake.exe" set "CMAKE_DIR=%%R\Tools\CMake_64\bin"
)

if not defined QT_ROOT goto :noqt
if not defined MINGW_DIR goto :nomingw
if not exist "%QT_ROOT%\bin\windeployqt.exe" goto :noqt

set "PATH=%MINGW_DIR%\bin;%QT_ROOT%\bin;%CMAKE_DIR%;%PATH%"

echo.
echo [1/4] Configuring (Release)...
cmake -S . -B build-release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT_ROOT%"
if errorlevel 1 goto :fail

echo.
echo [2/4] Building...
cmake --build build-release -j 4
if errorlevel 1 goto :fail

echo.
echo [3/4] Collecting Qt libraries...
if exist dist rmdir /s /q dist
mkdir "dist\ChoreQuest"
copy /y "build-release\ChoreQuest.exe" "dist\ChoreQuest\" >nul
if errorlevel 1 goto :fail
windeployqt --release --no-translations "dist\ChoreQuest\ChoreQuest.exe"
if errorlevel 1 goto :fail

copy /y "gemini_config.example.json" "dist\ChoreQuest\" >nul
copy /y "dist_README.txt" "dist\ChoreQuest\README.txt" >nul
rem marker: keep ALL data (save, profile, photos, API key) next to the exe
echo portable> "dist\ChoreQuest\portable.txt"

echo.
echo [4/4] Creating zip...
powershell -NoProfile -Command "Compress-Archive -Path 'dist\ChoreQuest' -DestinationPath 'dist\ChoreQuest.zip' -Force"

echo.
echo ============================================================
echo  DONE.  Run:  dist\ChoreQuest\ChoreQuest.exe
echo  Zip for sharing:  dist\ChoreQuest.zip
echo ============================================================
pause
exit /b 0

:noqt
echo.
echo ERROR: Qt 6 (MinGW 64-bit) was not found in C:\Qt, D:\Qt or E:\Qt.
echo Open build_release.bat in Notepad and set QT_ROOT / MINGW_DIR manually.
pause
exit /b 1

:nomingw
echo.
echo ERROR: MinGW compiler was not found (expected C:\Qt\Tools\mingw*_64).
echo Open build_release.bat in Notepad and set MINGW_DIR manually.
pause
exit /b 1

:fail
echo.
echo ERROR: build failed. Scroll up to see the first error message.
pause
exit /b 1
