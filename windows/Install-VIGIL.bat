@echo off
setlocal
title VIGIL Setup & Launcher

set "INSTALL_DIR=%LOCALAPPDATA%\VIGIL"
set "EXE_PATH=%INSTALL_DIR%\vigil.exe"
set "LOCAL_EXE=%~dp0vigil.exe"

if exist "%LOCAL_EXE%" (
    echo Starting VIGIL from this folder...
    start "" /d "%~dp0" "%LOCAL_EXE%"
    exit /b 0
)

if exist "%EXE_PATH%" (
    echo VIGIL is already installed at:
    echo   %INSTALL_DIR%
    echo.
    choice /c LU /n /m "Press L to Launch now, or U to Update to the latest version: "
    if errorlevel 2 goto :download
    start "" /d "%INSTALL_DIR%" "%EXE_PATH%"
    exit /b 0
)

:download
echo.
echo Downloading the latest VIGIL for Windows from GitHub...
echo No admin rights or developer tools are needed.
echo.

powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$ErrorActionPreference = 'Stop';" ^
  "[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12;" ^
  "$dest = Join-Path $env:LOCALAPPDATA 'VIGIL';" ^
  "$zip = Join-Path $env:TEMP 'vigil-windows.zip';" ^
  "$stage = Join-Path $env:TEMP 'vigil-windows-unpack';" ^
  "Write-Host 'Checking latest release...';" ^
  "$rel = Invoke-RestMethod -Uri 'https://api.github.com/repos/ilyemir/vigil/releases/latest' -Headers @{ 'User-Agent' = 'VIGIL-Installer' };" ^
  "$asset = $rel.assets | Where-Object { $_.name -like '*windows-x86_64.zip' } | Select-Object -First 1;" ^
  "if (-not $asset) { throw 'No Windows package was found on the latest GitHub release yet. Visit https://github.com/ilyemir/vigil/releases to check available downloads.' }" ^
  "Write-Host ('Downloading ' + $asset.name + '...');" ^
  "Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $zip -UseBasicParsing;" ^
  "if (Test-Path $stage) { Remove-Item -Recurse -Force $stage };" ^
  "Expand-Archive -Path $zip -DestinationPath $stage -Force;" ^
  "$srcExe = Get-ChildItem -Path $stage -Filter 'vigil.exe' -Recurse | Select-Object -First 1;" ^
  "if (-not $srcExe) { throw 'The downloaded package did not contain vigil.exe.' }" ^
  "$srcRoot = $srcExe.Directory.FullName;" ^
  "New-Item -ItemType Directory -Force -Path $dest | Out-Null;" ^
  "Copy-Item -Path (Join-Path $srcRoot '*') -Destination $dest -Recurse -Force;" ^
  "$ws = New-Object -ComObject WScript.Shell;" ^
  "$ico = Join-Path $dest 'assets\logo.ico';" ^
  "$exe = Join-Path $dest 'vigil.exe';" ^
  "$desktopLnk = $ws.CreateShortcut((Join-Path ([Environment]::GetFolderPath('Desktop')) 'VIGIL.lnk'));" ^
  "$desktopLnk.TargetPath = $exe; $desktopLnk.WorkingDirectory = $dest;" ^
  "if (Test-Path $ico) { $desktopLnk.IconLocation = $ico }; $desktopLnk.Save();" ^
  "$menuDir = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs';" ^
  "$menuLnk = $ws.CreateShortcut((Join-Path $menuDir 'VIGIL.lnk'));" ^
  "$menuLnk.TargetPath = $exe; $menuLnk.WorkingDirectory = $dest;" ^
  "if (Test-Path $ico) { $menuLnk.IconLocation = $ico }; $menuLnk.Save();" ^
  "Remove-Item -Force $zip -ErrorAction SilentlyContinue;" ^
  "Remove-Item -Recurse -Force $stage -ErrorAction SilentlyContinue;" ^
  "Write-Host 'Installed VIGIL and added Desktop + Start Menu shortcuts.'"

if errorlevel 1 (
    echo.
    echo ==============================================================
    echo Could not install VIGIL automatically.
    echo Please check your internet connection or download the latest
    echo Windows release directly from:
    echo   https://github.com/ilyemir/vigil/releases/latest
    echo ==============================================================
    echo.
    pause
    exit /b 1
)

echo.
echo All set! Launching VIGIL...
start "" /d "%INSTALL_DIR%" "%EXE_PATH%"
exit /b 0
