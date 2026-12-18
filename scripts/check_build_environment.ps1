param(
    [string]$ExpectedMsvcLinker = ""
)
$ErrorActionPreference = "Stop"

function Test-VersionAtLeast([version]$Actual, [version]$Minimum) {
    return $Actual -ge $Minimum
}

$cmake = Get-Command cmake.exe -ErrorAction SilentlyContinue
if (-not $cmake) { throw "cmake.exe was not found in PATH." }
$line = (& cmake --version | Select-Object -First 1)
$verText = ($line -replace '^cmake version\s+','').Trim()
$ver = [version]$verText
if (-not (Test-VersionAtLeast $ver ([version]'3.20'))) {
    throw "CMake >= 3.20 is required; found $verText"
}
Write-Host "CMake: $verText"

$ninja = Get-Command ninja.exe -ErrorAction SilentlyContinue
if ($ninja) { Write-Host "Ninja: $(& ninja --version) ($($ninja.Source))" } else { Write-Warning "ninja.exe not found in PATH" }

$cl = Get-Command cl.exe -ErrorAction SilentlyContinue
if ($cl) {
    Write-Host "MSVC cl.exe: $($cl.Source)"
} else {
    Write-Warning "cl.exe not found. Run this script from an x64 MSVC developer environment or use scripts/build_windows.ps1, which attempts to load vcvars64.bat."
}

$link = $null
if ($ExpectedMsvcLinker) {
    if (-not (Test-Path $ExpectedMsvcLinker)) { throw "Expected MSVC linker does not exist: $ExpectedMsvcLinker" }
    $link = (Resolve-Path $ExpectedMsvcLinker).Path
} else {
    $linkCmd = Get-Command link.exe -ErrorAction SilentlyContinue
    if ($linkCmd) { $link = $linkCmd.Source }
}
if ($link) {
    Write-Host "MSVC link.exe: $link"
    if ($link -match '(?i)(strawberry|mingw|msys|[/\\]ld\.exe$)') {
        throw "Non-MSVC linker selected for Windows MSVC build: $link"
    }
} elseif ($cl) {
    throw "link.exe was not found although cl.exe is available. Re-run vcvars64.bat / Visual Studio Developer Command Prompt."
}

$ld = [Environment]::GetEnvironmentVariable('LD', 'Process')
if ($ld) {
    Write-Warning "LD is set to '$ld'. CMake can use LD to override MSVC link.exe. scripts/build_windows.ps1 clears this for MSVC builds."
}

if (Test-Path "CMakeUserPresets.json") {
    $j = Get-Content "CMakeUserPresets.json" -Raw | ConvertFrom-Json
    Write-Host "CMakeUserPresets.json schema version: $($j.version)"
    if ([int]$j.version -gt 2) {
        Write-Warning "User preset schema >2 can fail on older CMake installations. Prefer schema version 2 for this release."
    }
}

& cmake --list-presets
