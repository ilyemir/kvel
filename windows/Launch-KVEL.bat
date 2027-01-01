@echo off
setlocal
title KVEL

set "APP_DIR=%~dp0"
set "EXE_PATH=%APP_DIR%kvel.exe"

if not exist "%EXE_PATH%" (
    echo.
    echo Could not find kvel.exe next to this launcher.
    echo Please make sure you extracted the whole zip folder first,
    echo then double-click Launch-KVEL.bat again.
    echo.
    pause
    exit /b 1
)

if not exist "%APP_DIR%assets\scenes" (
    echo.
    echo The assets folder is missing next to kvel.exe.
    echo Please extract all files from the zip archive together.
    echo.
    pause
    exit /b 1
)

start "" /d "%APP_DIR%" "%EXE_PATH%"
exit /b 0
