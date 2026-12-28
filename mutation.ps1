$root = $PSScriptRoot
$work = Join-Path $root "build\mutation"

if (Test-Path $work) { Remove-Item $work -Recurse -Force }
New-Item -ItemType Directory -Path $work | Out-Null
$report = Join-Path $work "results.txt"

function Log($text) {
    Write-Host $text
    Add-Content -Path $report -Value $text
}

function New-Copy($name) {
    $dir = Join-Path $work $name
    New-Item -ItemType Directory -Path $dir | Out-Null
    foreach ($item in "src", "include", "tests", "run_tests.ps1", "run_console_tests.ps1") {
        Copy-Item (Join-Path $root $item) $dir -Recurse
    }
    return $dir
}

$dir = New-Copy "baseline"
$out = & powershell -ExecutionPolicy Bypass -File "$dir\run_tests.ps1" 2>&1
if ($LASTEXITCODE -ne 0) {
    $out | ForEach-Object { Log "$_" }
    Log "BASELINE FAILED: mutants were not run"
    exit 1
}
Log "Baseline: all tests pass"

$killed = 0
$valid = 0
foreach ($json in Get-ChildItem "$root\mutants\*.json") {
    $m = Get-Content $json.FullName -Raw | ConvertFrom-Json
    $dir = New-Copy $m.id
    $path = Join-Path $dir $m.file
    $text = [IO.File]::ReadAllText($path).Replace("`r`n", "`n")

    $count = [regex]::Matches($text, [regex]::Escape($m.find)).Count
    if ($count -ne 1) {
        Log "$($m.id) INVALID: 'find' text occurs $count times"
        continue
    }
    [IO.File]::WriteAllText($path, $text.Replace($m.find, $m.replace))

    $out = & powershell -ExecutionPolicy Bypass -File "$dir\run_tests.ps1" 2>&1
    $code = $LASTEXITCODE
    $out | Set-Content (Join-Path $work "$($m.id).log")

    if ($out -match "BUILD FAILED") {
        Log "$($m.id) INVALID: does not compile"
        continue
    }
    $valid++
    if ($code -eq 0) {
        Log "$($m.id) ($($m.type)) SURVIVED"
    } else {
        $killed++
        $fails = @($out | Where-Object { "$_" -match "^FAIL " }) -join ", "
        Log "$($m.id) ($($m.type)) KILLED: $fails"
    }
}
Log "Valid: $valid, killed: $killed"