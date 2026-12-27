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