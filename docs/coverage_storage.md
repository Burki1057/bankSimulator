# Statement and Decision Coverage: src/storage.c

Command: `powershell -ExecutionPolicy Bypass -File .\coverage.ps1`
Tool: gcov 6.3.0 (MinGW). Tests: TC-S01 to S04, TC-L01 to L28, TC-W01 to W16.

All functions of storage.c are included.

| Measure | Before new tests | After new tests |
|---|---|---|
| Lines executed (of 205) | 96.10% (197) | 97.07% (199) |
| Branch outcomes taken (of 152) | 86.18% (131) | 93.42% (142) |

Line coverage is used to estimate statement coverage, since the code is
mostly one statement per line. A `for` header holds several expressions
on one line. gcov counts branch outcomes per condition, so a compound
decision has more outcomes than true and false.

## Lines not executed
| Line | Code | Reason |
|---|---|---|
| 25 | realloc failure | Needs memory fault injection |
| 212 | read error | Needs I/O fault injection |
| 312, 313 | write or close failure | Needs I/O fault injection |
| 334 | backup path too long | Infeasible: the .tmp path has the same length and is checked first |
| 340 | restore the backup | Needs rename to fail after the backup was made |

## Branch outcomes not taken
| Line | Outcomes | Reason |
|---|---|---|
| 24, 211, 311, 339 | 5 | Same faults as above |
| 220 | 1 | Only reachable after a read error |
| 292 | 1 | Needs an snprintf failure |
| 322, 333 | 3 | Infeasible: path length is already checked |