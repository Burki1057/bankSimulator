# Statement and Decision Coverage: banking modules

Command: `powershell -ExecutionPolicy Bypass -File .\coverage.ps1`
Tool: gcov 6.3.0 (MinGW). All unit tests in tests/unit.

| File | Lines executed | Branch outcomes taken |
|---|---|---|
| accounts.c | 100.00% (80/80) | 98.48% (65/66) |
| money.c | 100.00% (21/21) | 100.00% (22/22) |
| session.c | 100.00% (20/20) | 83.33% (20/24) |
| storage.c | 97.07% (199/205) | 93.42% (142/152) |
| transactions.c | 97.19% (173/178) | 97.19% (173/178) |
| validate.c | 100.00% (18/18) | 95.00% (38/40) |
| Total | 97.89% (511/522) | 95.44% (460/482) |

Not yet measured: main.c (command loop, prompts and role check). It
needs console tests.
Gaps of storage.c are explained in coverage_storage.md.
