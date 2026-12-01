@echo off
REM #############################################################################
REM ##                                                                         ##
REM ## build_and_flash.bat                     (c) Wolfram Plettscher 12/2026 ##
REM ##                                                                         ##
REM #############################################################################

REM ESP32 Project Build & Flash Script
REM This script builds and flashes the ESP32_Touch project

cd /d "%~dp0.."

echo.
echo ============================================================
echo ESP32_Touch Project Build & Flash
echo ============================================================
echo.

REM Try to find idf.py in common locations
setlocal enabledelayedexpansion

set "IDF_PY_FOUND=0"
set "IDF_PATH="

REM Check VS Code extension location
for /d %%D in ("%USERPROFILE%\.vscode\extensions\espressif.esp-idf-extension*") do (
    if exist "%%D\esp-idf\tools\idf.py" (
        set "IDF_PATH=%%D\esp-idf\tools\idf.py"
        set "IDF_PY_FOUND=1"
        goto found_idf
    )
)

REM Check common install locations
if exist "C:\tools\esp-idf\tools\idf.py" (
    set "IDF_PATH=C:\tools\esp-idf\tools\idf.py"
    set "IDF_PY_FOUND=1"
    goto found_idf
)

:found_idf
if !IDF_PY_FOUND! == 1 (
    echo Found idf.py at: !IDF_PATH!
    echo.
    echo Building project...
    python "!IDF_PATH!" build
    if errorlevel 1 (
        echo.
        echo ERROR: Build failed!
        exit /b 1
    )
    echo.
    echo Build successful! Now flashing...
    echo.
    python "!IDF_PATH!" flash -p COM10
    if errorlevel 1 (
        echo.
        echo ERROR: Flash failed!
        exit /b 1
    )
    echo.
    echo ============================================================
    echo SUCCESS: Project built and flashed!
    echo ============================================================
) else (
    echo.
    echo ERROR: Could not find idf.py
    echo.
    echo Please ensure ESP-IDF is installed via:
    echo   - VS Code ESP-IDF Extension, OR
    echo   - Manual installation to C:\tools\esp-idf
    echo.
    exit /b 1
)

endlocal
