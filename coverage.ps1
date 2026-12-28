$root = $PSScriptRoot
$dir  = Join-Path $root "build\coverage"

if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
New-Item -ItemType Directory -Path $dir | Out-Null
Push-Location $dir

$modules = @(Get-ChildItem "$root\src\*.c" | Where-Object { $_.Name -ne "main.c" })
foreach ($m in $modules) {
    & gcc -std=c11 -O0 --coverage "-I$root\include" -c $m.FullName -o "$($m.BaseName).o"
}
$objects = @($modules | ForEach-Object { "$($_.BaseName).o" })

foreach ($test in Get-ChildItem "$root\tests\unit\test_*.c") {
    $exe = "$($test.BaseName).exe"
    $linked = $objects
    if (Select-String -Path $test.FullName -Pattern '^\s*bool\s+history_add\s*\(' -Quiet) {
        $linked = @($objects | Where-Object { $_ -ne "storage.o" })
    }

    & gcc -std=c11 --coverage "-I$root\include" $linked $test.FullName -o $exe
    if ($LASTEXITCODE -ne 0) { Write-Host "BUILD FAILED: $($test.BaseName)"; continue }
    & ".\$exe" | Out-Null
    Write-Host "$($test.BaseName): exit code $LASTEXITCODE"
}

$summary = foreach ($m in $modules) { & gcov -b -c "$($m.BaseName).o" }
$summary | Set-Content summary.txt
$summary | ForEach-Object { Write-Host $_ }
Pop-Location
# main.c is measured by running the console cases
$mainDir = Join-Path $root "build\maincov"
if (Test-Path $mainDir) { Remove-Item $mainDir -Recurse -Force }
New-Item -ItemType Directory -Path $mainDir | Out-Null
Push-Location $mainDir
foreach ($s in Get-ChildItem "$root\src\*.c") {
    & gcc -std=c11 -O0 --coverage "-I$root\include" -c $s.FullName -o "$($s.BaseName).o"
}
& gcc --coverage (Get-ChildItem *.o).Name -o bank.exe
foreach ($case in Get-ChildItem "$root\tests\console" -Directory) {
    New-Item -ItemType Directory -Path "$($case.Name)\data" | Out-Null
    if (Test-Path "$($case.FullName)\accounts.csv") { Copy-Item "$($case.FullName)\accounts.csv" "$($case.Name)\data" }
    Push-Location $case.Name
    Get-Content "$($case.FullName)\input.txt" | ..\bank.exe | Out-Null
    Pop-Location
}
& gcov -b -c main.o | Select-Object -First 6
Pop-Location
