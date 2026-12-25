$root = $PSScriptRoot
$dir  = Join-Path $root "build\coverage"

if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
New-Item -ItemType Directory -Path $dir | Out-Null
Push-Location $dir

& gcc -std=c11 -O0 --coverage "-I$root\include" -c "$root\src\storage.c" -o storage.o
& gcc -std=c11 "-I$root\include" -c "$root\src\validate.c" -o validate.o

foreach ($name in "test_storage", "test_load", "test_save") {
    & gcc -std=c11 --coverage "-I$root\include" storage.o validate.o "$root\tests\unit\$name.c" -o "$name.exe"
    & ".\$name.exe"
}

& gcov -b -c storage.o | Tee-Object -FilePath summary.txt
Pop-Location