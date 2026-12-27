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
| transactions.c | 97.19% (173/178) | 97.19% (173/178) |
| validate.c | 100.00% (18/18) | 95.00% (38/40) |
| Total | 98.02% (643/656) | 95.90% (562/586) |

Not executed in main.c: the two lines after a failed save. This is
feasible with a file system fault but was not tested.
Gaps of storage.c are explained in coverage_storage.md.
