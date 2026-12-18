@echo off
setlocal
where sfdk >nul 2>nul || (echo ERROR: sfdk not found. Install/configure Sailfish SDK.& exit /b 2)
pushd mobile\sailfish
if not "%~1"=="" sfdk config target=%~1
if errorlevel 1 (popd & exit /b %errorlevel%)
sfdk build
set RC=%errorlevel%
popd
exit /b %RC%
