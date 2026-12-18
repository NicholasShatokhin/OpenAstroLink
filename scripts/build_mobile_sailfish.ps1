param([string]$Target = "")
$ErrorActionPreference = "Stop"
if (-not (Get-Command sfdk -ErrorAction SilentlyContinue)) { throw "sfdk not found. Install/configure the Sailfish SDK first." }
Push-Location mobile/sailfish
try {
    if ($Target) { sfdk config target=$Target }
    sfdk build
    exit $LASTEXITCODE
} finally { Pop-Location }
