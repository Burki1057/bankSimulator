$root  = $PSScriptRoot
$build = Join-Path $root "build\m3_tests"
if (Test-Path $build) { Remove-Item $build -Recurse -Force }
New-Item -ItemType Directory -Path $build | Out-Null

$sources = @(Get-ChildItem "$root\src\*.c" | Where-Object { $_.Name -ne "main.c" } | ForEach-Object { $_.FullName })
$tests = @(
    "$root\tests\unit\test_transactions.c",
    "$root\tests\integration\test_integration.c",
    "$root\tests\acceptance\test_acceptance.c",
    "$root\tests\random\test_random_transactions.c"
)
$failed = 0

foreach ($testPath in $tests) {
    $name = [System.IO.Path]::GetFileNameWithoutExtension($testPath)
    $dir  = Join-Path $build $name
    New-Item -ItemType Directory -Path $dir | Out-Null
    $exe  = Join-Path $dir "$name.exe"

    Write-Host "== $name =="
    $out = & gcc -std=c11 -Wall -Wextra -Wpedantic -Werror "-I$root\include" $sources $testPath -o $exe 2>&1
    if ($LASTEXITCODE -ne 0) {
        $out | ForEach-Object { Write-Host "$_" }
        Write-Host "BUILD FAILED: $name"
        $failed++
        continue
    }

    Push-Location $dir
    $out = & $exe 2>&1
    $code = $LASTEXITCODE
    Pop-Location
    $out | ForEach-Object { Write-Host "$_" }
    if ($code -ne 0) { $failed++ }
}

if ($failed -gt 0) { exit 1 }
exit 0
