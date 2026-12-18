@echo off
setlocal
if "%OAL_QT_ANDROID_ROOT%"=="" (
  echo ERROR: Set OAL_QT_ANDROID_ROOT to the Qt 6 Android arm64_v8a kit.
  exit /b 2
)
set "BUILD_DIR=build\mobile-android-arm64"
set "PACKAGE=apk"
if not "%~1"=="" set "PACKAGE=%~1"
set "QT_CMAKE=%OAL_QT_ANDROID_ROOT%\bin\qt-cmake.bat"
if not exist "%QT_CMAKE%" (
  echo ERROR: qt-cmake.bat not found: %QT_CMAKE%
  exit /b 2
)
set "HOST_ARG="
if not "%OAL_QT_HOST_PATH%"=="" set "HOST_ARG=-DQT_HOST_PATH=%OAL_QT_HOST_PATH%"
call "%QT_CMAKE%" -S mobile\android -B "%BUILD_DIR%" -DQT_ANDROID_BUILD_ALL_ABIS=OFF %HOST_ARG%
if errorlevel 1 exit /b %errorlevel%
cmake --build "%BUILD_DIR%" --parallel
if errorlevel 1 exit /b %errorlevel%
cmake --build "%BUILD_DIR%" --target %PACKAGE%
exit /b %errorlevel%
