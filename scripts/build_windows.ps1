param(
    [string]$Preset = "my-windows-observatory",
    [switch]$Clean,
    [int]$Jobs = 0,
    [switch]$NoAutoDeps,
    [switch]$BootstrapDeps,
    [string]$QtVersion = "6.10.0",
    [string]$QhyVersion = "26.06.04"
)
$ErrorActionPreference = "Stop"
$root = (Resolve-Path "$PSScriptRoot/..").Path
Set-Location $root

function Get-LatestVisualStudioPath {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $path = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null
        if ($LASTEXITCODE -eq 0 -and $path) { return ($path | Select-Object -First 1).Trim() }
    }
    return $null
}

function Import-VcVars64 {
    $cl = Get-Command cl.exe -ErrorAction SilentlyContinue
    if ($cl -and $env:VCToolsInstallDir) { return }

    $candidates = @()
    $latestVs = Get-LatestVisualStudioPath
    if ($latestVs) { $candidates += (Join-Path $latestVs 'VC\Auxiliary\Build\vcvars64.bat') }
    $candidates += @(
        "$env:ProgramFiles\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat",
        "$env:ProgramFiles\Microsoft Visual Studio\18\Professional\VC\Auxiliary\Build\vcvars64.bat",
        "$env:ProgramFiles\Microsoft Visual Studio\18\Enterprise\VC\Auxiliary\Build\vcvars64.bat",
        "$env:ProgramFiles\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat",
        "$env:ProgramFiles\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat",
        "$env:ProgramFiles\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat",
        "${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
    ) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -Unique
    if (-not $candidates) { throw "MSVC x64 environment not found. Install Visual Studio C++ tools (VS 2022 or newer)." }
    $vcvars = $candidates[0]
    Write-Host "Loading MSVC environment: $vcvars"
    $lines = & cmd.exe /s /c "`"call `"$vcvars`" >nul && set`""
    foreach ($line in $lines) {
        $idx = $line.IndexOf('=')
        if ($idx -gt 0) { [Environment]::SetEnvironmentVariable($line.Substring(0,$idx),$line.Substring($idx+1),'Process') }
    }
}

Import-VcVars64

function Ensure-Ninja {
    # Prefer Visual Studio's Ninja over unrelated distributions (for example Strawberry Perl).
    # Ninja itself is toolchain-neutral, but choosing the VS copy keeps the MSVC build environment deterministic.
    $candidates = @()
    $latestVs = Get-LatestVisualStudioPath
    if ($latestVs) { $candidates += (Join-Path $latestVs 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe') }
    $candidates += @(
        "$env:ProgramFiles\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe",
        "$env:ProgramFiles\Microsoft Visual Studio\18\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe",
        "$env:ProgramFiles\Microsoft Visual Studio\18\Enterprise\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe",
        "$env:ProgramFiles\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe",
        "$env:ProgramFiles\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe",
        "$env:ProgramFiles\Microsoft Visual Studio\2022\Enterprise\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe",
        "${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
    ) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -Unique
    if ($candidates) {
        $dir = Split-Path -Parent $candidates[0]
        $env:PATH = "$dir;$env:PATH"
        return
    }
    if (Get-Command ninja.exe -ErrorAction SilentlyContinue) { return }
    throw "Ninja was not found. Install Ninja or the Visual Studio CMake tools component."
}

function Resolve-MsvcLinker {
    if ($env:VCToolsInstallDir) {
        $candidate = Join-Path $env:VCToolsInstallDir 'bin\Hostx64\x64\link.exe'
        if (Test-Path $candidate) { return (Resolve-Path $candidate).Path }
    }
    $cmd = Get-Command link.exe -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    throw "MSVC link.exe was not found after loading vcvars64.bat."
}

function Initialize-MsvcToolchainHygiene {
    $linker = Resolve-MsvcLinker
    if ($linker -match '(?i)(strawberry|mingw|msys|\\ld\.exe$|/ld\.exe$)') {
        throw "Refusing non-MSVC linker for the Windows MSVC preset: $linker"
    }

    # CMake honors LD on Windows. A Strawberry/MinGW LD can therefore silently replace link.exe
    # even when cl.exe is the selected compiler. Remove GNU binutils hints for this MSVC-only wrapper.
    foreach ($name in @('LD','AR','RANLIB','NM','STRIP','OBJCOPY','OBJDUMP')) {
        $value = [Environment]::GetEnvironmentVariable($name, 'Process')
        if ($value) {
            Write-Host "Ignoring $name=$value for deterministic MSVC build"
            [Environment]::SetEnvironmentVariable($name, $null, 'Process')
        }
    }
    foreach ($name in @('LDFLAGS','LINK')) {
        $value = [Environment]::GetEnvironmentVariable($name, 'Process')
        if ($value -and $value -match '(?i)(strawberry|mingw|msys|ld\.exe|-Wl,)') {
            Write-Host "Ignoring contaminated $name=$value for deterministic MSVC build"
            [Environment]::SetEnvironmentVariable($name, $null, 'Process')
        }
    }

    Write-Host "MSVC link.exe: $linker"
    return $linker
}

function Resolve-PresetBinaryDir([string]$Name) {
    $all = @()
    $project = Get-Content "$root/CMakePresets.json" -Raw | ConvertFrom-Json
    $all += @($project.configurePresets)
    $userPath = "$root/CMakeUserPresets.json"
    if (Test-Path $userPath) { $all += @((Get-Content $userPath -Raw | ConvertFrom-Json).configurePresets) }

    $seen = @{}
    $current = $Name
    while ($current -and -not $seen.ContainsKey($current)) {
        $seen[$current] = $true
        $preset = $all | Where-Object { $_.name -eq $current } | Select-Object -First 1
        if (-not $preset) { break }
        if ($preset.binaryDir) { return $preset.binaryDir.Replace('${sourceDir}', $root) }
        if ($preset.inherits -is [System.Array]) { $current = [string]$preset.inherits[0] }
        else { $current = [string]$preset.inherits }
    }
    return "$root/build/windows-observatory-msvc-ninja"
}

function Repair-ContaminatedCMakeCache([string]$BinaryDir) {
    $cache = Join-Path $BinaryDir 'CMakeCache.txt'
    if (-not (Test-Path $cache)) { return }
    $bad = Select-String -Path $cache -Pattern '^CMAKE_LINKER(?::[^=]+)?=.*(?:Strawberry|MinGW|MSYS|[/\\]ld\.exe)' -CaseSensitive:$false -ErrorAction SilentlyContinue
    if ($bad) {
        Write-Warning "Removing contaminated CMake cache: cached linker is not MSVC link.exe ($($bad.Line))"
        Remove-Item -Force $cache -ErrorAction SilentlyContinue
        Remove-Item -Recurse -Force (Join-Path $BinaryDir 'CMakeFiles') -ErrorAction SilentlyContinue
        Remove-Item -Force (Join-Path $BinaryDir 'build.ninja') -ErrorAction SilentlyContinue
        Remove-Item -Force (Join-Path $BinaryDir 'rules.ninja') -ErrorAction SilentlyContinue
    }
}

Ensure-Ninja
$msvcLinker = Initialize-MsvcToolchainHygiene

$cmakeExtra = @("-DCMAKE_LINKER:FILEPATH=$($msvcLinker.Replace('\','/'))")
if (-not $NoAutoDeps) {
    $depRecord = "$root\.oal\native-deps-windows-x64.json"
    $need = $BootstrapDeps -or -not (Test-Path $depRecord)
    if (-not $need) {
        try {
            $d = Get-Content $depRecord -Raw | ConvertFrom-Json
            if (-not (Test-Path "$($d.OAS_QT_ROOT)\lib\cmake\Qt6\Qt6Config.cmake")) { $need = $true }
            if (-not (Test-Path "$($d.OpenCV_DIR)\OpenCVConfig.cmake")) { $need = $true }
            if (-not (Test-Path "$($d.QHYCCD_INCLUDE_DIR)\qhyccd.h")) { $need = $true }
            if (-not $d.LibDataChannel_DIR -or -not (Get-ChildItem $d.LibDataChannel_DIR -File -Filter '*Config.cmake' -ErrorAction SilentlyContinue)) { $need = $true }
        } catch { $need = $true }
    }
    if ($need) {
        & "$PSScriptRoot\bootstrap_native_dependencies.ps1" -QtVersion $QtVersion -QhyVersion $QhyVersion
    }
    $d = Get-Content $depRecord -Raw | ConvertFrom-Json
    foreach ($name in @('OAS_QT_ROOT','CMAKE_PREFIX_PATH','OpenCV_DIR','LibDataChannel_DIR','QHYCCD_INCLUDE_DIR','QHYCCD_LIBRARY','QHYCCD_RUNTIME_DIR','QHYCCD_ROOT','ZWO_ASI_INCLUDE_DIR','ZWO_ASI_LIBRARY','ZWO_ASI_RUNTIME_DIR','ZWO_ASI_ROOT','ZWO_EAF_INCLUDE_DIR','ZWO_EAF_LIBRARY','ZWO_EAF_RUNTIME_DIR','ZWO_EAF_ROOT','CANON_EDSDK_INCLUDE_DIR','CANON_EDSDK_LIBRARY','CANON_EDSDK_RUNTIME_DIR','CANON_EDSDK_ROOT')) {
        $prop = $d.PSObject.Properties[$name]
        if ($prop -and $prop.Value) { $cmakeExtra += "-D${name}=$($prop.Value)" }
    }
}

& "$PSScriptRoot/check_build_environment.ps1" -ExpectedMsvcLinker $msvcLinker

$dir = Resolve-PresetBinaryDir $Preset
if ($Clean) {
    Write-Host "Cleaning $dir"
    Remove-Item -Recurse -Force $dir -ErrorAction SilentlyContinue
} else {
    Repair-ContaminatedCMakeCache $dir
}
cmake --preset $Preset @cmakeExtra
if ($Jobs -gt 0) { cmake --build --preset $Preset --parallel $Jobs }
else { cmake --build --preset $Preset --parallel }
