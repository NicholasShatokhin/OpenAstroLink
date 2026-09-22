@echo off
setlocal
set "SCRIPT_DIR=%~dp0"
where powershell.exe >nul 2>nul
if errorlevel 1 (
  echo ERROR: powershell.exe was not found. OpenAstroLink's Windows HIL wrapper requires Windows PowerShell. 1>&2
  exit /b 127
)
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%SCRIPT_DIR%qualify_windows_beta.ps1" %*
exit /b %ERRORLEVEL%
