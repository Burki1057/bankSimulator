# Statement and Decision Coverage: all available modules

Command: `powershell -ExecutionPolicy Bypass -File .\coverage.ps1`
Tool: gcov 6.3.0 (MinGW). All unit tests in tests/unit.

| File | Lines executed | Branch outcomes taken |
|---|---|---|
| accounts.c | 100.00% (80/80) | 98.48% (65/66) |
| money.c | 100.00% (21/21) | 100.00% (22/22) |
| storage.c | 97.07% (199/205) | 93.42% (142/152) |
| transactions.c | 92.16% (47/51) | 83.33% (40/48) |
| validate.c | 100.00% (18/18) | 95.00% (38/40) |
| Total | 97.33% (365/375) | 93.60% (307/328) |

Not yet included: session.c (not merged). main.c is excluded because it
holds console input and output.
Gaps of storage.c are explained in coverage_storage.md.
