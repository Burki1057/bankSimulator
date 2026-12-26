# Data Flow Testing: `tactions_withdrawal` (`src/transactions.c`)

## Control-Flow Node Map (`tactions_withdrawal`, lines 27–87)
| Node | Lines | Statement / Predicate |
|---|---|---|
| N1 | 27 | Entry: `tactions_withdrawal(..., amountKurus)` |
| N2 | 29–30 | `if (!bank \|\| !session \|\| session->role == ROLE_NONE)` -> `return TACTIONS_ERR_NOT_LOGGED_IN;` |
| N3 | 32–33 | `if (amountKurus <= 0)` -> `return TACTIONS_ERR_INVALID_AMOUNT;` |
| N4–N7 | 35–43 | `acc = findAccountByID(...)`, not found / locked / disabled guards |
| N8 | 45 | `const char *expectedOwner = NULL;` |
| N9 | 46 | `if (session->role == ROLE_STANDARD)` |
| N10 | 48 | `expectedOwner = session->owner;` |
| N11 | 50 | `else if (session->role == ROLE_ADMIN)` |
| N12 | 52 | `expectedOwner = ownerInput;` |
| N13 | 56 | `else return TACTIONS_ERR_ROLE_NOT_FOUND;` |
| N14 | 59–60 | `if (!expectedOwner \|\| strcmp(acc->owner, expectedOwner) != 0)` -> `return TACTIONS_ERR_OWNER_MISMATCH;` |
| N15 | 62 | `if (session->role == ROLE_STANDARD)` |
| N16 | 64–65 | `if (amountKurus > WITHDRAWAL_LIMIT - session->withdrawn)` -> `return TACTIONS_ERR_SESSION_LIMIT;` |
| N17 | 68 | `Kurus fee = tactions_calculateFee(acc->plan);` |
| N18 | 69–70 | `if (acc->balance < fee \|\| amountKurus > acc->balance - fee)` -> `return TACTIONS_ERR_INSUFFICIENT_FUNDS;` |
| N19 | 71 | `Kurus newBalance = acc->balance - amountKurus - fee;` |
| N20 | 73–78 | `memset(&tx, 0, sizeof(tx)); ... tx.amount = amountKurus; if (!history_add(bank, &tx))` |
| N21 | 81–84 | `acc->balance = newBalance; acc->transaction_count += 1; if (session->role == ROLE_STANDARD) session->withdrawn += amountKurus;` |
| N22 | 86 | `return TACTIONS_OK;` |

## Variable Definitions, C-Uses, and P-Uses
| Variable | Def Lines | C-Use Lines | P-Use Edges |
|---|---|---|---|
| `expectedOwner` | 45, 48, 52 | — | `(59, T)`, `(59, F)` |
| `amountKurus` | 27 | 71, 77, 84 | `(32, T)`, `(32, F)`, `(64, T)`, `(64, F)`, `(69, T)`, `(69, F)` |
| `fee` | 68 | 71 | `(69, T)`, `(69, F)` |

Note on `expectedOwner` at line 45: `expectedOwner = NULL` is a defensive initialiser. On every feasible path reaching line 59, `session->role` is either `ROLE_STANDARD` (redefined at line 48) or `ROLE_ADMIN` (redefined at line 52), because any other role returns early at line 56. Thus `Def(45)` is killed before any use.

## All-Defs (AD)
| Def | Covered Use | Test case |
|---|---|---|
| `expectedOwner` @ 48 | `(59, F)` | TC-T02 |
| `expectedOwner` @ 52 | `(59, F)` | TC-T05a |
| `amountKurus` @ 27 | `(32, F)` / 71 | TC-T02 |
| `fee` @ 68 | `(69, F)` / 71 | TC-T02 |

## All-C-Uses / Some-P-Uses (ACU+SPU)
| Def | C-Use | Test case |
|---|---|---|
| `amountKurus` @ 27 | 71 (`newBalance`) | TC-T02 |
| `amountKurus` @ 27 | 77 (`tx.amount`) | TC-T02 |
| `amountKurus` @ 27 | 84 (`session->withdrawn`) | TC-T02 |
| `fee` @ 68 | 71 (`newBalance`) | TC-T02 |

## All-P-Uses / Some-C-Uses (APU+SCU)
| Def | P-Use | Test case |
|---|---|---|
| `expectedOwner` @ 48 | `(59, T)` | TC-T07f |
| `expectedOwner` @ 48 | `(59, F)` | TC-T02 |
| `expectedOwner` @ 52 | `(59, T)` | TC-T05b, TC-T05c |
| `expectedOwner` @ 52 | `(59, F)` | TC-T05a |
| `amountKurus` @ 27 | `(32, T)` | TC-T07a, TC-T07b |
| `amountKurus` @ 27 | `(32, F)` | TC-T02 |
| `amountKurus` @ 27 | `(64, T)` | TC-T03b |
| `amountKurus` @ 27 | `(64, F)` | TC-T02, TC-T03c |
| `amountKurus` @ 27 | `(69, T)` | TC-T04a, TC-T17f |
| `amountKurus` @ 27 | `(69, F)` | TC-T02, TC-T04b |
| `fee` @ 68 | `(69, T)` | TC-T04a, TC-T17e |
| `fee` @ 68 | `(69, F)` | TC-T02, TC-T04b |

## All-Uses (AU)
Every feasible `(Def, C-Use)` and `(Def, P-Use)` pair above is covered by `TC-T02`, `TC-T03b`, `TC-T03c`, `TC-T04a`, `TC-T04b`, `TC-T05a`, `TC-T05b`, `TC-T05c`, `TC-T07a`, `TC-T07f`, `TC-T17e`, and `TC-T17f`.

## All-DU-Paths (ADUP)
`tactions_withdrawal` is loop-free, so every DU-pair has at most two simple paths (via `ROLE_STANDARD` N9→N10 vs `ROLE_ADMIN` N11→N12):

| Variable | DU-Path | Test case |
|---|---|---|
| `expectedOwner` | `48 -> 59 (T)` | TC-T07f |
| `expectedOwner` | `48 -> 59 (F)` | TC-T02 |
| `expectedOwner` | `52 -> 59 (T)` | TC-T05b, TC-T05c |
| `expectedOwner` | `52 -> 59 (F)` | TC-T05a |
| `amountKurus` | `27 -> 32 (T)` | TC-T07a |
| `amountKurus` | `27 -> 32 (F) -> ... -> 64 (T)` | TC-T03b |
| `amountKurus` | `27 -> 32 (F) -> ... -> 64 (F) -> 68 -> 69 (T)` (Standard) | TC-T04a |
| `amountKurus` | `27 -> 32 (F) -> ... -> 62 (F) -> 68 -> 69 (T)` (Admin) | TC-T17f |
| `amountKurus` | `27 -> 32 (F) -> ... -> 64 (F) -> 68 -> 69 (F) -> 71 -> 77 -> 84` (Standard) | TC-T02 |
| `amountKurus` | `27 -> 32 (F) -> ... -> 62 (F) -> 68 -> 69 (F) -> 71 -> 77` (Admin) | TC-T05a |
| `fee` | `68 -> 69 (T)` (`acc->balance < fee` and `amountKurus > acc->balance - fee`) | TC-T17e, TC-T04a |
| `fee` | `68 -> 69 (F) -> 71` | TC-T02 |

Coverage achieved across all 5 criteria (AD, ACU+SPU, APU+SCU, AU, ADUP): **100%** of feasible pairs and paths.
