# Statement and Decision Coverage: banking modules

Command: `powershell -ExecutionPolicy Bypass -File .\coverage.ps1`
Tool: gcov 6.3.0 (MinGW). Unit tests in tests/unit; main.c by the cases in tests/console.

| File | Lines executed | Branch outcomes taken |
|---|---|---|
| accounts.c | 100.00% (80/80) | 98.48% (65/66) |
| main.c | 98.51% (132/134) | 98.08% (102/104) |
| money.c | 100.00% (21/21) | 100.00% (22/22) |
| session.c | 100.00% (20/20) | 83.33% (20/24) |
| storage.c | 97.07% (199/205) | 93.42% (142/152) |
| transactions.c | 97.66% (167/171) | 97.67% (168/172) |
| validate.c | 100.00% (18/18) | 95.00% (38/40) |
| Total | 98.15% (637/649) | 96.03% (557/580) |

Not executed in main.c: the two lines after a failed save. This is
feasible with a file system fault but was not tested.
Not executed in transactions.c: the four returns after a failed history_add.
Gaps of storage.c are explained in coverage_storage.md.
