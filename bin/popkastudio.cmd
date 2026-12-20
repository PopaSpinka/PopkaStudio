@echo off
rem Start PopkaStudio on Windows: its helper (studio\studio.py) and the editor in your browser - http://localhost:8466.
rem Ctrl+C here (or closing this window) stops it. Installed by install.ps1 (the Python in .venv, arduino-cli in .tools\bin).
rem   popkastudio update   the newest version, your own changes to its files with it (as the Update button)
rem   popkastudio back     the version before the last update - also when PopkaStudio doesn't start any more
rem   popkastudio check NAME [BOARD... or all]   a piece of your own (DEVELOPMENT.md) built for the page and for its board
rem   popkastudio load NAME [BOARD]              a whole screen of your own onto the board on the cable
setlocal
set "DIR=%~dp0.."
for %%I in ("%DIR%") do set "DIR=%%~fI"
set "PY=%DIR%\.venv\Scripts\python.exe"
if not exist "%PY%" (
  rem (the installer's download step didn't finish - no internet, closed early: finish it here, in this window)
  echo PopkaStudio's tools are not installed yet - installing them now ^(5-20 minutes the first time^)...
  powershell -NoProfile -ExecutionPolicy Bypass -File "%DIR%\install.ps1" -Setup
)
if not exist "%PY%" (
  echo.
  echo The install did not finish. Its log: "%DIR%\install.log"
  pause
  exit /b 1
)
set "PATH=%DIR%\.tools\bin;%PATH%"
rem UTF-8 everywhere: the log's dashes and the tools' output (arduino-cli, esptool) - not the console's code page
set "PYTHONUTF8=1"
if /i "%~1"=="update" goto keep
if /i "%~1"=="back" goto keep
if /i "%~1"=="check" goto check
if /i "%~1"=="load" goto load
set "URL=http://localhost:8466"
title PopkaStudio
curl.exe -s -o NUL "%URL%/api/about" >NUL 2>&1 && (
  start "" "%URL%"
  exit /b 0
)
rem The page once the helper answers (up to 30 s: a first start can be slow while an antivirus looks at Python). In this
rem window (start /b), never -WindowStyle Hidden: that would hide this very window - and the terminal it was typed in
start "" /b powershell -NoProfile -Command "for ($i = 0; $i -lt 60; $i++) { try { $null = Invoke-WebRequest -UseBasicParsing -TimeoutSec 1 '%URL%/api/about'; break } catch { Start-Sleep -Milliseconds 500 } }; Start-Process '%URL%'"
"%PY%" "%DIR%\studio\studio.py" %*
exit /b %ERRORLEVEL%
:keep
"%PY%" "%DIR%\studio\keep.py" %1 "%DIR%" %2 %3
exit /b %ERRORLEVEL%
:check
"%PY%" "%DIR%\studio\studio.py" --piece %2 %3 %4 %5 %6 %7 %8 %9
exit /b %ERRORLEVEL%
:load
"%PY%" "%DIR%\studio\studio.py" --load %2 %3
exit /b %ERRORLEVEL%
