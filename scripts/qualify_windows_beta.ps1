param(
    [string]$BuildDir = "build/windows-observatory-vs2022",
    [ValidateSet("Registry", "QhyHighRate", "PreviewMatrix", "All")]
    [string]$Mode = "Registry",
    [int]$HttpPort = 18080,
    [int]$WsPort = 18090,
    [switch]$UseExistingNode,
    [int]$DurationSeconds = 60,
    [int]$MatrixDurationSeconds = 20,
    [double]$ExposureSec = 0.001,
    [int]$Gain = 0,
    [int]$BitsPerSample = 8,
    [int]$PreviewMaxWidth = 1280,
    [double[]]$PreviewFpsList = @(15, 30, 60, 0),
    [double]$MinThroughputRatio = 0.90,
    [string]$QhyDeviceId = "",
    [string]$EvidenceDir = ""
)

$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest

$root = (Resolve-Path "$PSScriptRoot/..").Path
$buildPath = Join-Path $root $BuildDir
if (-not (Test-Path $buildPath)) { throw "Build directory not found: $buildPath" }
$buildPath = (Resolve-Path $buildPath).Path

if (-not $EvidenceDir) {
    $stamp = Get-Date -Format "yyyyMMdd_HHmmss"
    $EvidenceDir = Join-Path $root "evidence/hil/beta_runtime_$stamp"
} elseif (-not [System.IO.Path]::IsPathRooted($EvidenceDir)) {
    $EvidenceDir = Join-Path $root $EvidenceDir
}
New-Item -ItemType Directory -Path $EvidenceDir -Force | Out-Null
$EvidenceDir = (Resolve-Path $EvidenceDir).Path

$baseUri = "http://127.0.0.1:$HttpPort/api/v1"
$ownedNode = $null
$connectedByScript = $false

function Write-JsonFile([string]$Path, $Value) {
    $Value | ConvertTo-Json -Depth 16 | Set-Content -Path $Path -Encoding UTF8
}

function Invoke-OalGet([string]$Path) {
    $r = Invoke-RestMethod -Method Get -Uri ($baseUri + $Path) -TimeoutSec 15
    if (-not $r.ok) { throw "OAL GET $Path failed: $($r.error.message)" }
    return $r.data
}

function Invoke-OalPost([string]$Path, $Body = @{}) {
    $json = $Body | ConvertTo-Json -Depth 12 -Compress
    $r = Invoke-RestMethod -Method Post -Uri ($baseUri + $Path) -ContentType "application/json" -Body $json -TimeoutSec 30
    if (-not $r.ok) { throw "OAL POST $Path failed: $($r.error.message)" }
    return $r.data
}

function Wait-OalReady([int]$TimeoutSeconds = 45) {
    $deadline = (Get-Date).AddSeconds($TimeoutSeconds)
    do {
        try {
            $null = Invoke-OalGet "/node/info"
            return
        } catch {
            Start-Sleep -Milliseconds 300
        }
    } while ((Get-Date) -lt $deadline)
    throw "OpenAstroLink node did not become ready at $baseUri within $TimeoutSeconds seconds."
}

function Find-NodeExecutable {
    $direct = Join-Path $buildPath "openastrolink-node.exe"
    if (Test-Path $direct) { return $direct }
    $hit = Get-ChildItem -Path $buildPath -Filter "openastrolink-node.exe" -File -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $hit) { throw "openastrolink-node.exe not found under $buildPath" }
    return $hit.FullName
}

function Start-QualificationNode {
    if ($UseExistingNode) {
        Wait-OalReady
        return
    }

    $runtimeDiag = Join-Path $root "scripts/diagnose_windows_runtime.ps1"
    if (Test-Path $runtimeDiag) {
        & $runtimeDiag -BuildDir $BuildDir -Strict | Tee-Object -FilePath (Join-Path $EvidenceDir "runtime_abi_check.log")
        if ($LASTEXITCODE -ne 0) { throw "Windows runtime ABI diagnostic failed with exit code $LASTEXITCODE" }
    }

    $exe = Find-NodeExecutable
    $stdout = Join-Path $EvidenceDir "node.stdout.log"
    $stderr = Join-Path $EvidenceDir "node.stderr.log"
    $args = @("--http-port", "$HttpPort", "--ws-port", "$WsPort", "--no-autoconnect", "--no-stellarium")
    $script:ownedNode = Start-Process -FilePath $exe -ArgumentList $args -WorkingDirectory $buildPath -RedirectStandardOutput $stdout -RedirectStandardError $stderr -PassThru
    Wait-OalReady
}

function Stop-QualificationNode {
    if (-not $script:ownedNode) { return }
    try {
        if (-not $script:ownedNode.HasExited) {
            Stop-Process -Id $script:ownedNode.Id -ErrorAction SilentlyContinue
            $script:ownedNode.WaitForExit(5000) | Out-Null
        }
    } finally {
        $script:ownedNode = $null
    }
}

function Test-Registry {
    $drivers = (Invoke-OalGet "/drivers").drivers
    Write-JsonFile (Join-Path $EvidenceDir "native_registry.json") $drivers
    $ids = @($drivers | ForEach-Object { $_.driverId })
    $required = @("oal.canon", "oal.zwo.eaf")
    $missing = @($required | Where-Object { $_ -notin $ids })
    if ($missing.Count -gt 0) { throw "Native registry is missing: $($missing -join ', ')" }

    if (-not $UseExistingNode) {
        Start-Sleep -Seconds 1
        $combined = ""
        foreach ($name in @("node.stdout.log", "node.stderr.log")) {
            $path = Join-Path $EvidenceDir $name
            if (Test-Path $path) { $combined += "`n" + (Get-Content $path -Raw -ErrorAction SilentlyContinue) }
        }
        $badImagePattern = '(?i)ERROR_BAD_EXE_FORMAT|not a valid Win32 application|Win32 error\s*193|error\s*193'
        if ($combined -match $badImagePattern) {
            throw "Win32 loader error detected in node startup logs. See $EvidenceDir"
        }
    }

    [pscustomobject]@{
        Check = "native-registry"
        CanonLoaded = ($ids -contains "oal.canon")
        ZwoEafLoaded = ($ids -contains "oal.zwo.eaf")
        LoaderLogChecked = (-not $UseExistingNode)
        Result = "PASS"
    }
}

function Wait-QhyDevice([int]$TimeoutSeconds = 45) {
    $null = Invoke-OalPost "/drivers/refresh" @{}
    $deadline = (Get-Date).AddSeconds($TimeoutSeconds)
    do {
        $devices = (Invoke-OalGet "/drivers/devices").devices
        $matches = @($devices | Where-Object { $_.driverId -eq "oal.qhy" -and $_.type -eq "camera" })
        if ($QhyDeviceId) { $matches = @($matches | Where-Object { $_.id -eq $QhyDeviceId }) }
        if ($matches.Count -gt 0) { return $matches[0] }
        Start-Sleep -Milliseconds 500
    } while ((Get-Date) -lt $deadline)
    if ($QhyDeviceId) { throw "QHY device '$QhyDeviceId' was not discovered." }
    throw "No oal.qhy camera was discovered."
}

function Ensure-QhyMainCamera {
    $configured = (Invoke-OalGet "/devices").devices
    $main = @($configured | Where-Object { $_.type -eq "camera" -and $_.role -eq "main" -and $_.connected }) | Select-Object -First 1
    if ($main) {
        if ($main.backend -notlike "native:oal.qhy/*") {
            throw "Main camera is already connected to '$($main.backend)'. Disconnect it or run this qualification on a clean node."
        }
        return $main.backend
    }

    $qhy = Wait-QhyDevice
    $escapedId = [System.Uri]::EscapeDataString([string]$qhy.id)
    $backend = "native:oal.qhy/$escapedId"
    $null = Invoke-OalPost "/devices/connect" @{ type = "camera"; role = "main"; backend = $backend; endpoint = "" }
    $script:connectedByScript = $true
    return $backend
}

function Get-SerFrameCount([string]$Path) {
    if (-not (Test-Path $Path)) { throw "SER file not found: $Path" }
    $fs = [System.IO.File]::Open($Path, 'Open', 'Read', 'ReadWrite')
    try {
        if ($fs.Length -lt 42) { throw "SER file is too small: $Path" }
        $fs.Position = 38
        $b = New-Object byte[] 4
        if ($fs.Read($b, 0, 4) -ne 4) { throw "Could not read SER frame count: $Path" }
        return [System.BitConverter]::ToUInt32($b, 0)
    } finally {
        $fs.Dispose()
    }
}

function Get-SidecarFrameCount([string]$Path) {
    if (-not (Test-Path $Path)) { throw "SER sidecar not found: $Path" }
    $line = Get-Content $Path | Where-Object { $_ -match '^Frames=' } | Select-Object -First 1
    if (-not $line) { throw "Frames= entry not found in sidecar: $Path" }
    return [uint32]($line.Substring(7))
}

function Get-Median([double[]]$Values) {
    if (-not $Values -or $Values.Count -eq 0) { return 0.0 }
    $sorted = @($Values | Sort-Object)
    $n = $sorted.Count
    if (($n % 2) -eq 1) { return [double]$sorted[[int]($n / 2)] }
    return ([double]$sorted[$n / 2 - 1] + [double]$sorted[$n / 2]) / 2.0
}

function Run-QhySer([double]$PreviewFps, [int]$Seconds, [string]$Label) {
    $null = Ensure-QhyMainCamera
    $safeLabel = $Label -replace '[^A-Za-z0-9_.-]', '_'
    $serPath = Join-Path $EvidenceDir ("qhy_{0}.ser" -f $safeLabel)
    $body = @{
        exposureSec = $ExposureSec
        gain = $Gain
        offset = 0
        binX = 1
        binY = 1
        captureFpsLimit = 0
        previewFpsLimit = $PreviewFps
        previewJpegQuality = 82
        bitsPerSample = $BitsPerSample
        previewMaxWidth = $PreviewMaxWidth
        debayer = $false
        recordSer = $true
        serPath = $serPath
    }

    $op = Invoke-OalPost "/cameras/main/live-view" $body
    $opId = [string]$op.id
    if (-not $opId) { throw "Live View start did not return an operation id." }

    $samples = New-Object System.Collections.Generic.List[object]
    $deadline = (Get-Date).AddSeconds($Seconds)
    do {
        Start-Sleep -Milliseconds 750
        $state = Invoke-OalGet ("/operations/{0}" -f $opId)
        if ($state.state -eq "failed") { throw "Live View failed: $($state.problem.message)" }
        if ($state.progressDetail) {
            $d = $state.progressDetail
            $samples.Add([pscustomobject]@{
                utc = (Get-Date).ToUniversalTime().ToString("o")
                frames = [int64]$d.frames
                captureFps = [double]$d.captureFps
                recordFps = [double]$d.recordFps
                previewFps = [double]$d.previewFps
                previewDropped = [int64]$d.previewDropped
                recordDropped = [int64]$d.recordDropped
                transport = [string]$d.transport
            })
        }
        if ($state.state -in @("failed", "cancelled", "succeeded")) { break }
    } while ((Get-Date) -lt $deadline)

    $state = Invoke-OalGet ("/operations/{0}" -f $opId)
    if ($state.state -in @("queued", "running")) {
        $null = Invoke-OalPost ("/operations/{0}/cancel" -f $opId) @{}
    }

    $stopDeadline = (Get-Date).AddSeconds(20)
    do {
        Start-Sleep -Milliseconds 250
        $state = Invoke-OalGet ("/operations/{0}" -f $opId)
    } while ($state.state -in @("queued", "running") -and (Get-Date) -lt $stopDeadline)
    if ($state.state -in @("queued", "running")) { throw "Live View operation did not stop after cancellation: $opId" }
    if ($state.state -eq "failed") { throw "Live View failed while stopping: $($state.problem.message)" }

    $samplesPath = Join-Path $EvidenceDir ("qhy_{0}_telemetry.csv" -f $safeLabel)
    $samples | Export-Csv -Path $samplesPath -NoTypeInformation -Encoding UTF8
    Write-JsonFile (Join-Path $EvidenceDir ("qhy_{0}_final_operation.json" -f $safeLabel)) $state

    $final = $state.result
    if (-not $final) { throw "Cancelled Live View has no final result telemetry. Rebuild the current repository before HIL." }
    if ([int64]$final.recordDropped -ne 0) { throw "recordDropped is non-zero: $($final.recordDropped)" }

    $metadataPath = [string]$final.metadataPath
    if (-not $metadataPath) {
        $metadataPath = [System.IO.Path]::ChangeExtension($serPath, ".txt")
    }
    $headerFrames = Get-SerFrameCount $serPath
    $sidecarFrames = Get-SidecarFrameCount $metadataPath
    $telemetryFrames = [uint32]$final.recordFrames
    if ($headerFrames -ne $telemetryFrames -or $sidecarFrames -ne $telemetryFrames) {
        throw "SER frame-count mismatch: telemetry=$telemetryFrames header=$headerFrames sidecar=$sidecarFrames"
    }

    $usable = @($samples | Where-Object { $_.frames -gt 5 })
    if ($usable.Count -gt 4) { $usable = @($usable | Select-Object -Skip ([int]($usable.Count / 3))) }
    $captureMedian = Get-Median @($usable | ForEach-Object { [double]$_.captureFps })
    $recordMedian = Get-Median @($usable | ForEach-Object { [double]$_.recordFps })
    $previewMedian = Get-Median @($usable | ForEach-Object { [double]$_.previewFps })

    return [pscustomobject]@{
        Label = $Label
        PreviewFpsLimit = if ($PreviewFps -le 0) { "MAX" } else { $PreviewFps }
        DurationRequestedSec = $Seconds
        CaptureFpsMedian = [math]::Round($captureMedian, 3)
        RecordFpsMedian = [math]::Round($recordMedian, 3)
        PreviewFpsMedian = [math]::Round($previewMedian, 3)
        CaptureFrames = [int64]$final.frames
        RecordFrames = [int64]$final.recordFrames
        PreviewFrames = [int64]$final.previewFrames
        PreviewDropped = [int64]$final.previewDropped
        RecordDropped = [int64]$final.recordDropped
        SerHeaderFrames = $headerFrames
        SidecarFrames = $sidecarFrames
        SerPath = $serPath
        MetadataPath = $metadataPath
        Result = "PASS"
    }
}

function Test-PreviewMatrix {
    $rows = New-Object System.Collections.Generic.List[object]
    foreach ($fps in $PreviewFpsList) {
        $label = if ($fps -le 0) { "preview_MAX" } else { "preview_$([int]$fps)" }
        Write-Host "Running QHY preview matrix case: $label"
        $rows.Add((Run-QhySer -PreviewFps $fps -Seconds $MatrixDurationSeconds -Label $label))
    }
    $best = ($rows | Measure-Object -Property RecordFpsMedian -Maximum).Maximum
    if ($best -le 0) { throw "Preview matrix produced no measurable recording throughput." }
    foreach ($row in $rows) {
        $ratio = [double]$row.RecordFpsMedian / [double]$best
        $row | Add-Member -NotePropertyName ThroughputRatioToBest -NotePropertyValue ([math]::Round($ratio, 4))
        if ($ratio -lt $MinThroughputRatio) {
            $row.Result = "FAIL"
        }
    }
    $rows | Export-Csv -Path (Join-Path $EvidenceDir "preview_matrix_summary.csv") -NoTypeInformation -Encoding UTF8
    Write-JsonFile (Join-Path $EvidenceDir "preview_matrix_summary.json") $rows
    $failed = @($rows | Where-Object { $_.Result -ne "PASS" })
    if ($failed.Count -gt 0) {
        throw "Preview matrix throughput changed by more than the allowed ratio $MinThroughputRatio. See preview_matrix_summary.csv"
    }
    return $rows
}

$summary = New-Object System.Collections.Generic.List[object]
try {
    Start-QualificationNode

    if ($Mode -in @("Registry", "All")) {
        Write-Host "Checking Canon + ZWO EAF native registry/runtime loader..."
        $summary.Add((Test-Registry))
    }

    if ($Mode -in @("QhyHighRate", "All")) {
        Write-Host "Running QHY camera-max + Preview=60 SER qualification..."
        $summary.Add((Run-QhySer -PreviewFps 60 -Seconds $DurationSeconds -Label "high_rate_preview_60"))
    }

    if ($Mode -in @("PreviewMatrix", "All")) {
        $matrix = Test-PreviewMatrix
        foreach ($row in $matrix) { $summary.Add($row) }
    }

    $summary | Export-Csv -Path (Join-Path $EvidenceDir "qualification_summary.csv") -NoTypeInformation -Encoding UTF8
    Write-JsonFile (Join-Path $EvidenceDir "qualification_summary.json") $summary
    Write-Host "OPENASTROLINK_BETA_RUNTIME_QUALIFICATION_PASS"
    Write-Host "Evidence: $EvidenceDir"
} finally {
    if ($connectedByScript) {
        try { $null = Invoke-OalPost "/devices/camera/disconnect" @{} } catch { Write-Warning $_.Exception.Message }
    }
    Stop-QualificationNode
}
