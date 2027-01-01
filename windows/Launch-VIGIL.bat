@echo off
setlocal
title VIGIL

set "APP_DIR=%~dp0"
set "EXE_PATH=%APP_DIR%vigil.exe"

if not exist "%EXE_PATH%" (
    echo.
    echo Could not find vigil.exe next to this launcher.
    echo Please make sure you extracted the whole zip folder first,
    echo then double-click Launch-VIGIL.bat again.
    echo.
    pause
    exit /b 1
)

if not exist "%APP_DIR%assets\scenes" (
    echo.
    echo The assets folder is missing next to vigil.exe.
    echo Please extract all files from the zip archive together.
    echo.
    pause
    exit /b 1
)

start "" /d "%APP_DIR%" "%EXE_PATH%"
exit /b 0
