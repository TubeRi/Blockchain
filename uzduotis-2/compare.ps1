$ErrorActionPreference = 'Stop'

function Invoke-Native {
    param([string]$Program, [string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Program failed with exit code $LASTEXITCODE"
    }
}

function Get-Snapshot {
    param([string]$Commit, [string]$Destination)
    $archive = "$Destination.zip"
    Invoke-Native git @('-C', $repo, 'archive', '--format=zip', "--output=$archive", $Commit, 'uzduotis-2')
    Expand-Archive -LiteralPath $archive -DestinationPath $Destination
    Join-Path $Destination 'uzduotis-2'
}

function Invoke-Version {
    param([string]$Version, [string]$Source, [string]$Tests)
    $target = Join-Path $output $Version
    New-Item -ItemType Directory -Path $target | Out-Null
    $flags = @('-std=c++17', '-O2', '-Wall', '-Wextra', '-Wpedantic')
    $modules = @((Join-Path $Source 'chain.cpp'), (Join-Path $Source 'hash.cpp'))
    $app = Join-Path $target 'blockchain.exe'
    $testApp = Join-Path $target 'tests.exe'
    $testFile = Join-Path $target 'tests.cpp'
    Copy-Item -LiteralPath $Tests -Destination $testFile

    Invoke-Native g++ ($flags + @((Join-Path $Source 'main.cpp')) + $modules + @('-o', $app))
    Invoke-Native g++ ($flags + @('-I', $Source, $testFile) + $modules + @('-o', $testApp))
    Invoke-Native $testApp @() | Set-Content (Join-Path $target 'tests.log')

    foreach ($scenario in 'small', 'full') {
        $csv = Join-Path $target "$scenario.csv"
        $arguments = @('--seed', '1701', '--snapshot', $csv)
        if ($scenario -eq 'small') { $arguments += '--small' }
        $log = Join-Path $target "$scenario.log"
        Invoke-Native $app $arguments | Set-Content $log
        Write-Host "$Version $scenario"
        Get-Content $log -Tail 1 | Write-Host
    }
}

function Get-StableLog {
    param([string]$Path)
    (Get-Content -LiteralPath $Path | ForEach-Object {
        $_ -replace ' (kasimo_s|laikas_s)=[^ ]+', '' `
           -replace 'pradine_busena=.*', 'pradine_busena=' `
           -replace '(nepakanka lesu) \(turima=\d+, reikia=\d+\)$', '$1'
    }) -join "`n"
}

$repo = Split-Path -Parent $PSScriptRoot
$output = Join-Path ([IO.Path]::GetTempPath()) ('blockchain-compare-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $output | Out-Null
$v01 = Get-Snapshot 'e04ed1e2444f4228a1e2294dfb0b4b604fababbc' (Join-Path $output 'source-v0.1')
$v02 = Get-Snapshot 'c74751c9254b9b77b66e2f2b99410366e47e5043' (Join-Path $output 'source-v0.2')
$commonTests = Join-Path $PSScriptRoot 'tests.cpp'

Invoke-Version 'v0.1' $v01 (Join-Path $v01 'tests.cpp')
Invoke-Version 'v0.2' $v02 $commonTests
Invoke-Version 'v0.3' $PSScriptRoot $commonTests

foreach ($scenario in 'small', 'full') {
    $old = Join-Path $output "v0.2/$scenario"
    $new = Join-Path $output "v0.3/$scenario"
    if ((Get-StableLog "$old.log") -cne (Get-StableLog "$new.log")) {
        throw "v0.2 and v0.3 differ in deterministic output for $scenario"
    }
    if ((Get-FileHash "$old.csv").Hash -ne (Get-FileHash "$new.csv").Hash) {
        throw "v0.2 and v0.3 initial balances differ for $scenario"
    }
    $candidateRows = @(Get-Content "$new.log" | Where-Object { $_ -match '^Kandidatas ' })
    $attempts = ($candidateRows | ForEach-Object {
        if ($_ -match 'bandymai=(\d+)') { [long]$Matches[1] }
    } | Measure-Object -Sum).Sum
    Write-Host "$scenario replay matched: candidates=$($candidateRows.Count), attempts=$attempts"
}
$smallLog = Get-Content (Join-Path $output 'v0.3/small.log') -Raw
if ($smallLog -notmatch 'nepakanka lesu \(turima=40, reikia=70\)') {
    throw 'v0.3 missing expected balance diagnostics'
}
Write-Host "All tests and replay checks passed. Logs and CSVs: $output"
