$root  = $PSScriptRoot
$build = Join-Path $root "build\console"
$exe   = Join-Path $build "bank.exe"

if (Test-Path $build) { Remove-Item $build -Recurse -Force }
New-Item -ItemType Directory -Path $build | Out-Null

$sources = @(Get-ChildItem "$root\src\*.c" | ForEach-Object { $_.FullName })
& gcc -std=c11 -Wall -Wextra -Wpedantic -Werror "-I$root\include" $sources -o $exe
if ($LASTEXITCODE -ne 0) { Write-Host "BUILD FAILED: bank.exe"; exit 1 }

function Same($actual, $expected) {
    if (-not (Test-Path $actual)) { return $false }
    $a = @(Get-Content $actual -Encoding UTF8) -join "`n"
    $e = @(Get-Content $expected -Encoding UTF8) -join "`n"
    return $a -ceq $e
}

$failed = 0
foreach ($case in Get-ChildItem "$root\tests\console" -Directory) {
    $dir  = Join-Path $build $case.Name
    $data = Join-Path $dir "data"
    New-Item -ItemType Directory -Path $data | Out-Null
    $input_csv = Join-Path $case.FullName "accounts.csv"
    if (Test-Path $input_csv) { Copy-Item $input_csv $data }

    Push-Location $dir
    Get-Content (Join-Path $case.FullName "input.txt") | & $exe |
        Set-Content "actual_output.txt" -Encoding UTF8
    $code = $LASTEXITCODE
    Pop-Location

    $problems = @()
    if ($code -ne 0) { $problems += "exit code $code" }
    if (-not (Same "$dir\actual_output.txt" "$($case.FullName)\expected_output.txt")) {
        $problems += "console"
    }

    $expected = Join-Path $case.FullName "expected_accounts.csv"
    if (-not (Test-Path $expected)) { $expected = $input_csv }
    if (Test-Path $expected) {
        if (-not (Same "$data\accounts.csv" $expected)) { $problems += "accounts.csv" }
    } elseif (Test-Path "$data\accounts.csv") {
        $problems += "accounts.csv was created"
    }

    $expected = Join-Path $case.FullName "expected_transactions.csv"
    if (Test-Path $expected) {
        if (-not (Same "$dir\transactions.csv" $expected)) { $problems += "transactions.csv" }
    } elseif (Test-Path "$dir\transactions.csv") {
        $problems += "transactions.csv was created"
    }

    if ($problems.Count -eq 0) {
        Write-Host "PASS $($case.Name)"
    } else {
        Write-Host "FAIL $($case.Name): $($problems -join ', ')"
        $failed++
    }
}

Write-Host "Console cases failed: $failed"
if ($failed -gt 0) { exit 1 }
exit 0
