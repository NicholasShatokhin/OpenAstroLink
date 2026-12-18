param(
    [string]$QtAndroidRoot = $env:OAL_QT_ANDROID_ROOT,
    [string]$QtHostPath = $env:OAL_QT_HOST_PATH,
    [string]$BuildDir = "build/mobile-android-arm64",
    [ValidateSet("apk","aab")][string]$Package = "apk"
)
$ErrorActionPreference = "Stop"
if (-not $QtAndroidRoot) { throw "Set OAL_QT_ANDROID_ROOT to the Qt 6 Android arm64_v8a kit, e.g. C:\Qt\6.10.0\android_arm64_v8a" }
$qtCmake = Join-Path $QtAndroidRoot "bin\qt-cmake.bat"
if (-not (Test-Path $qtCmake)) { $qtCmake = Join-Path $QtAndroidRoot "bin\qt-cmake.ps1" }
if (-not (Test-Path $qtCmake)) { throw "qt-cmake not found under $QtAndroidRoot" }
$args = @("-S","mobile/android","-B",$BuildDir,"-DQT_ANDROID_BUILD_ALL_ABIS=OFF")
if ($QtHostPath) { $args += "-DQT_HOST_PATH=$QtHostPath" }
& $qtCmake @args
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build $BuildDir --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build $BuildDir --target $Package
exit $LASTEXITCODE
