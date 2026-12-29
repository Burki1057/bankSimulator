# Branch outcomes not taken (27 of 590)

| Location | Count | Reason | Class |
|---|---|---|---|
| accounts.c 62 | 1 | Bank full; needs account_count set by hand | Infeasible in normal use |
| main.c 32, 33 | 3 | Owner not found among the active accounts | Feasible, not tested |
| main.c 82 | 1 | Standard user without an active account | Feasible, not tested |
| main.c 99 | 1 | Saving fails | Feasible with a file fault, not tested |
| main.c 238 | 1 | Only known commands reach this comparison | Infeasible |
| session.c 7, 24, 32 | 3 | NULL session pointer | Feasible, not tested |
| session.c 12 | 1 | Name of 81 bytes or more (malformed UTF-8) | Feasible, not tested |
| storage.c 24 | 1 | realloc fails | Feasible with fault injection, not tested |
| storage.c 211, 220 | 2 | File read error | Feasible with a file fault, not tested |
| storage.c 292 | 1 | snprintf encoding error | Infeasible in practice |
| storage.c 311 | 2 | Write or close fails | Feasible with a file fault, not tested |
| storage.c 322 | 1 | Temporary path too long at cleanup | Feasible, not tested |
| storage.c 333 | 2 | Paths already checked by the earlier write | Infeasible |
| storage.c 339 | 1 | No old file and rename fails | Feasible with a file fault, not tested |
| transactions.c 67, 127, 192, 270 | 4 | history_add fails | Feasible with a test double, not tested |
| validate.c 8 | 1 | Character after '9' in an account number | Feasible, not tested |
| validate.c 19 | 1 | Multi-byte UTF-8 name | Feasible, not tested |
