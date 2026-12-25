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
$tests = @(Get-ChildItem "$root\tests\unit\test_*.c")
$failed = 0

Log "Test run: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')"
Log "Commit:   $(git -C $root rev-parse --short HEAD)"

foreach ($test in $tests) {
    $name = $test.BaseName
    $dir  = Join-Path $build $name    
    New-Item -ItemType Directory -Path $dir | Out-Null
    $exe  = Join-Path $dir "$name.exe"

    Log "== $name =="
    $output = & gcc -std=c11 -Wall -Wextra -Wpedantic -Werror "-I$root\include" $sources $test.FullName -o $exe 2>&1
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

Log "Test programs: $($tests.Count), failed: $failed"
if ($tests.Count -eq 0 -or $failed -gt 0) { exit 1 }
exit 0