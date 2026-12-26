# Statement and Decision Coverage: all available modules

Command: `powershell -ExecutionPolicy Bypass -File .\coverage.ps1`
Tool: gcov 6.3.0 (MinGW). All unit tests in tests/unit. Date: 2026-12-26.

| File | Lines executed | Branch outcomes taken |
|---|---|---|
| money.c | 100.00% (21/21) | 100.00% (22/22) |
| validate.c | 100.00% (18/18) | 95.00% (38/40) |
| storage.c | 97.07% (199/205) | 93.42% (142/152) |
| transactions.c | 92.16% (47/51) | 83.33% (40/48) |
| Total | 96.61% (285/295) | 92.37% (242/262) |
