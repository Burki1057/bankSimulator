# Statement and Decision Coverage: src/transactions.c

Command (run in temporary directory outside repository):
`gcc -std=c11 -O0 --coverage -Iinclude -c src/transactions.c -o transactions.o`
`gcc -std=c11 --coverage -Iinclude transactions.o accounts.o storage.o validate.o money.o tests/unit/test_transactions.c -o test_transactions.exe`
`gcov -b -c transactions.o`
Tool: gcov 16.2.0 (MinGW-W64). Unit tests: `TC-T01` to `TC-T20n` (`tests/unit/test_transactions.c`).

All functions of `src/transactions.c` are included (`tactions_calculateFee`, `tactions_withdrawal`, `tactions_deposit`, `tactions_payBill`, `tactions_transfer`).

| Measure | Before new tests (178 lines) | After new tests & `account_find` (171 lines) |
|---|---|---|
| Lines executed | 79.78% (142 of 178) | 97.66% (167 of 171) |
| Branch outcomes taken | 63.48% (113 of 178) | 97.67% (168 of 172) |

Line coverage is used to estimate statement coverage, since `src/transactions.c` places one statement per line. `gcov -b -c` counts branch outcomes per atomic condition, so compound decisions report more than two outcomes.

## Lines not executed
| Line | Code | Reason |
|---|---|---|
| 86 | `return TACTIONS_ERR_HISTORY_ALLOC;` (`withdrawal`) | Needs `realloc` memory fault injection in `history_add` |
| 158 | `return TACTIONS_ERR_HISTORY_ALLOC;` (`deposit`) | Needs `realloc` memory fault injection in `history_add` |
| 237 | `return TACTIONS_ERR_HISTORY_ALLOC;` (`payBill`) | Needs `realloc` memory fault injection in `history_add` |
| 328 | `return TACTIONS_ERR_HISTORY_ALLOC;` (`transfer`) | Needs `realloc` memory fault injection in `history_add` |

## Branch outcomes not taken
| Line | Outcomes | Reason |
|---|---|---|
| 85 | 1 (`!history_add(...)` true) | Needs `realloc` memory fault injection |
| 157 | 1 (`!history_add(...)` true) | Needs `realloc` memory fault injection |
| 236 | 1 (`!history_add(...)` true) | Needs `realloc` memory fault injection |
| 327 | 1 (`!history_add(...)` true) | Needs `realloc` memory fault injection |
