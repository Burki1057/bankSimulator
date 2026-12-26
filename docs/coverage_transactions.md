# Statement and Decision Coverage: src/transactions.c

Command (run in temporary directory outside repository):
`gcc -std=c11 -O0 --coverage -Iinclude -c src/transactions.c -o transactions.o`
`gcov -b -c transactions.o`
Tool: gcov 16.2.0 (MinGW-W64). Unit tests: `TC-T01` to `TC-T20n` (`tests/unit/test_transactions.c`).

All functions of `src/transactions.c` are included (`findAccountByID`, `tactions_calculateFee`, `tactions_withdrawal`, `tactions_deposit`, `tactions_payBill`, `tactions_transfer`).

| Measure | Before new tests | After new tests |
|---|---|---|
| Lines executed (of 178) | 79.78% (142) | 97.19% (173) |
| Branch outcomes taken (of 178) | 63.48% (113) | 97.19% (173) |

Line coverage is used to estimate statement coverage, since `src/transactions.c` places one statement per line. `gcov -b -c` counts branch outcomes per atomic condition, so compound decisions report more than two outcomes.

## Lines not executed
| Line | Code | Reason |
|---|---|---|
| 11 | `return NULL;` in `findAccountByID` | Infeasible: all public callers reject `bank == NULL` before calling `findAccountByID` |
| 102 | `return TACTIONS_ERR_HISTORY_ALLOC;` (`withdrawal`) | Needs `realloc` memory fault injection in `history_add` |
| 174 | `return TACTIONS_ERR_HISTORY_ALLOC;` (`deposit`) | Needs `realloc` memory fault injection in `history_add` |
| 253 | `return TACTIONS_ERR_HISTORY_ALLOC;` (`payBill`) | Needs `realloc` memory fault injection in `history_add` |
| 344 | `return TACTIONS_ERR_HISTORY_ALLOC;` (`transfer`) | Needs `realloc` memory fault injection in `history_add` |

## Branch outcomes not taken
| Line | Outcomes | Reason |
|---|---|---|
| 10 | 1 (`bank == NULL` true) | Infeasible: public callers already return `TACTIONS_ERR_NOT_LOGGED_IN` when `bank == NULL` |
| 101 | 1 (`!history_add(...)` true) | Needs `realloc` memory fault injection |
| 173 | 1 (`!history_add(...)` true) | Needs `realloc` memory fault injection |
| 252 | 1 (`!history_add(...)` true) | Needs `realloc` memory fault injection |
| 343 | 1 (`!history_add(...)` true) | Needs `realloc` memory fault injection |
