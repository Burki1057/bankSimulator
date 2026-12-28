$root  = $PSScriptRoot
$build = Join-Path $root "build"
$log   = Join-Path $build "test_log.txt"

if (Test-Path $build) { Remove-Item $build -Recurse -Force }
New-Item -ItemType Directory -Path $build | Out-Null

function Log($text) {
    Write-Host $text
    Add-Content -Path $log -Value $text
}

$sources = @(Get-ChildItem "$root\src\*.c" |
             Where-Object { $_.Name -ne "main.c" } |
             ForEach-Object { $_.FullName })
$tests = @(Get-ChildItem "$root\tests\unit\test_*.c", "$root\tests\integration\test_*.c", "$root\tests\acceptance\test_*.c", "$root\tests\random\test_*.c", "$root\tests\output\test_*.c")
$failed = 0

Log "Commit:   $(git -C $root rev-parse --short HEAD)"

foreach ($test in $tests) {
    $name = $test.BaseName
    $dir  = Join-Path $build $name    
    New-Item -ItemType Directory -Path $dir | Out-Null
    $exe  = Join-Path $dir "$name.exe"

    Log "== $name =="
    $linked = $sources
    # A test with its own history_add replaces the one in storage.c
    if (Select-String -Path $test.FullName -Pattern '^\s*bool\s+history_add\s*\(' -Quiet) {
        $linked = @($sources | Where-Object { $_ -notlike "*storage.c" })
    }

    $output = & gcc -std=c11 -Wall -Wextra -Wpedantic -Werror "-I$root\include" $linked $test.FullName -o $exe 2>&1
    if ($LASTEXITCODE -ne 0) {
        $output | ForEach-Object { Log "$_" }
        Log "BUILD FAILED: $name"
        $failed++
        continue
    }

    Push-Location $dir
    $output = & $exe 2>&1
    $code = $LASTEXITCODE
    Pop-Location

    $output | ForEach-Object { Log "$_" }
    if ($code -ne 0) { $failed++ }
}

$output = & powershell -ExecutionPolicy Bypass -File "$root\run_console_tests.ps1" 2>&1
if ($LASTEXITCODE -ne 0) { $failed++ }
$output | ForEach-Object { Log "$_" }

Log "Test programs: $($tests.Count), failed: $failed"
if ($tests.Count -eq 0 -or $failed -gt 0) { exit 1 }
exit 0
