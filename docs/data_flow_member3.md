# Data Flow Testing: `tactions_withdrawal` (`src/transactions.c`)

## Control-Flow Node Map (`tactions_withdrawal`, lines 41–110)
| Node | Lines | Statement / Predicate |
|---|---|---|
| N1 | 41 | Entry: `tactions_withdrawal(..., amountKurus)` |
| N2 | 44–45 | `if (!bank \|\| !session \|\| session->role == ROLE_NONE)` -> `return TACTIONS_ERR_NOT_LOGGED_IN;` |
| N3 | 48–49 | `if (amountKurus <= 0)` -> `return TACTIONS_ERR_INVALID_AMOUNT;` |
| N4–N7 | 52–60 | `acc = findAccountByID(...)`, not found / locked / disabled guards |
| N8 | 63 | `const char *expectedOwner = NULL;` |
| N9 | 64 | `if (session->role == ROLE_STANDARD)` |
| N10 | 66 | `expectedOwner = session->owner;` |
| N11 | 68 | `else if (session->role == ROLE_ADMIN)` |
| N12 | 70 | `expectedOwner = ownerInput;` |
| N13 | 74 | `else return TACTIONS_ERR_ROLE_NOT_FOUND;` |
| N14 | 77–78 | `if (!expectedOwner \|\| strcmp(acc->owner, expectedOwner) != 0)` -> `return TACTIONS_ERR_OWNER_MISMATCH;` |
| N15 | 81 | `if (session->role == ROLE_STANDARD)` |
| N16 | 83–84 | `if (amountKurus > WITHDRAWAL_LIMIT - session->withdrawn)` -> `return TACTIONS_ERR_SESSION_LIMIT;` |
| N17 | 88 | `Kurus fee = tactions_calculateFee(acc->plan);` |
| N18 | 89–90 | `if (acc->balance < fee \|\| amountKurus > acc->balance - fee)` -> `return TACTIONS_ERR_INSUFFICIENT_FUNDS;` |
| N19 | 91 | `Kurus newBalance = acc->balance - amountKurus - fee;` |
| N20 | 94–102 | `memset(&tx, 0, sizeof(tx)); ... tx.amount = amountKurus; if (!history_add(bank, &tx))` |
| N21 | 104–107 | `acc->balance = newBalance; acc->transaction_count += 1; if (session->role == ROLE_STANDARD) session->withdrawn += amountKurus;` |
| N22 | 109 | `return TACTIONS_OK;` |

## Variable Definitions, C-Uses, and P-Uses
| Variable | Def Lines | C-Use Lines | P-Use Edges |
|---|---|---|---|
| `expectedOwner` | 63, 66, 70 | — | `(77, T)`, `(77, F)` |
| `amountKurus` | 41 | 91, 99, 107 | `(48, T)`, `(48, F)`, `(83, T)`, `(83, F)`, `(89, T)`, `(89, F)` |
| `fee` | 88 | 91 | `(89, T)`, `(89, F)` |

Note on `expectedOwner` at line 63: `expectedOwner = NULL` is a defensive initialiser. On every feasible path reaching line 77, `session->role` is either `ROLE_STANDARD` (redefined at line 66) or `ROLE_ADMIN` (redefined at line 70), because any other role returns early at line 74. Thus `Def(63)` is killed before any use.

## All-Defs (AD)
| Def | Covered Use | Test case |
|---|---|---|
| `expectedOwner` @ 66 | `(77, F)` | TC-T02 |
| `expectedOwner` @ 70 | `(77, F)` | TC-T05a |
| `amountKurus` @ 41 | `(48, F)` / 91 | TC-T02 |
| `fee` @ 88 | `(89, F)` / 91 | TC-T02 |

## All-C-Uses / Some-P-Uses (ACU+SPU)
| Def | C-Use | Test case |
|---|---|---|
| `amountKurus` @ 41 | 91 (`newBalance`) | TC-T02 |
| `amountKurus` @ 41 | 99 (`tx.amount`) | TC-T02 |
| `amountKurus` @ 41 | 107 (`session->withdrawn`) | TC-T02 |
| `fee` @ 88 | 91 (`newBalance`) | TC-T02 |

## All-P-Uses / Some-C-Uses (APU+SCU)
| Def | P-Use | Test case |
|---|---|---|
| `expectedOwner` @ 66 | `(77, T)` | TC-T07f |
| `expectedOwner` @ 66 | `(77, F)` | TC-T02 |
| `expectedOwner` @ 70 | `(77, T)` | TC-T05b, TC-T05c |
| `expectedOwner` @ 70 | `(77, F)` | TC-T05a |
| `amountKurus` @ 41 | `(48, T)` | TC-T07a, TC-T07b |
| `amountKurus` @ 41 | `(48, F)` | TC-T02 |
| `amountKurus` @ 41 | `(83, T)` | TC-T03b |
| `amountKurus` @ 41 | `(83, F)` | TC-T02, TC-T03c |
| `amountKurus` @ 41 | `(89, T)` | TC-T04a, TC-T17f |
| `amountKurus` @ 41 | `(89, F)` | TC-T02, TC-T04b |
| `fee` @ 88 | `(89, T)` | TC-T04a, TC-T17e |
| `fee` @ 88 | `(89, F)` | TC-T02, TC-T04b |

## All-Uses (AU)
Every feasible `(Def, C-Use)` and `(Def, P-Use)` pair above is covered by `TC-T02`, `TC-T03b`, `TC-T03c`, `TC-T04a`, `TC-T04b`, `TC-T05a`, `TC-T05b`, `TC-T05c`, `TC-T07a`, `TC-T07f`, `TC-T17e`, and `TC-T17f`.

## All-DU-Paths (ADUP)
`tactions_withdrawal` is loop-free, so every DU-pair has at most two simple paths (via `ROLE_STANDARD` N9→N10 vs `ROLE_ADMIN` N11→N12):

| Variable | DU-Path | Test case |
|---|---|---|
| `expectedOwner` | `66 -> 77 (T)` | TC-T07f |
| `expectedOwner` | `66 -> 77 (F)` | TC-T02 |
| `expectedOwner` | `70 -> 77 (T)` | TC-T05b, TC-T05c |
| `expectedOwner` | `70 -> 77 (F)` | TC-T05a |
| `amountKurus` | `41 -> 48 (T)` | TC-T07a |
| `amountKurus` | `41 -> 48 (F) -> ... -> 83 (T)` | TC-T03b |
| `amountKurus` | `41 -> 48 (F) -> ... -> 83 (F) -> 88 -> 89 (T)` (Standard) | TC-T04a |
| `amountKurus` | `41 -> 48 (F) -> ... -> 81 (F) -> 88 -> 89 (T)` (Admin) | TC-T17f |
| `amountKurus` | `41 -> 48 (F) -> ... -> 83 (F) -> 88 -> 89 (F) -> 91 -> 99 -> 107` (Standard) | TC-T02 |
| `amountKurus` | `41 -> 48 (F) -> ... -> 81 (F) -> 88 -> 89 (F) -> 91 -> 99` (Admin) | TC-T05a |
| `fee` | `88 -> 89 (T)` (`acc->balance < fee` and `amountKurus > acc->balance - fee`) | TC-T17e, TC-T04a |
| `fee` | `88 -> 89 (F) -> 91` | TC-T02 |

Coverage achieved across all 5 criteria (AD, ACU+SPU, APU+SCU, AU, ADUP): **100%** of feasible pairs and paths.
