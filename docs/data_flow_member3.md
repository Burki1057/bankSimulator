# Data Flow Testing: `tactions_withdrawal` (`src/transactions.c`)

## Control-Flow Node Map (`tactions_withdrawal`, lines 25–94)
| Node | Lines | Statement / Predicate |
|---|---|---|
| N1 | 25 | Entry: `tactions_withdrawal(..., amountKurus)` |
| N2 | 28–29 | `if (!bank \|\| !session \|\| session->role == ROLE_NONE)` -> `return TACTIONS_ERR_NOT_LOGGED_IN;` |
| N3 | 32–33 | `if (amountKurus <= 0)` -> `return TACTIONS_ERR_INVALID_AMOUNT;` |
| N4–N7 | 36–44 | `acc = account_find(...)`, not found / locked / disabled guards |
| N8 | 47 | `const char *expectedOwner = NULL;` |
| N9 | 48 | `if (session->role == ROLE_STANDARD)` |
| N10 | 50 | `expectedOwner = session->owner;` |
| N11 | 52 | `else if (session->role == ROLE_ADMIN)` |
| N12 | 54 | `expectedOwner = ownerInput;` |
| N13 | 58 | `else return TACTIONS_ERR_ROLE_NOT_FOUND;` |
| N14 | 61–62 | `if (!expectedOwner \|\| strcmp(acc->owner, expectedOwner) != 0)` -> `return TACTIONS_ERR_OWNER_MISMATCH;` |
| N15 | 65 | `if (session->role == ROLE_STANDARD)` |
| N16 | 67–68 | `if (amountKurus > WITHDRAWAL_LIMIT - session->withdrawn)` -> `return TACTIONS_ERR_SESSION_LIMIT;` |
| N17 | 72 | `Kurus fee = tactions_calculateFee(acc->plan);` |
| N18 | 73–74 | `if (acc->balance < fee \|\| amountKurus > acc->balance - fee)` -> `return TACTIONS_ERR_INSUFFICIENT_FUNDS;` |
| N19 | 75 | `Kurus newBalance = acc->balance - amountKurus - fee;` |
| N20 | 78–86 | `memset(&tx, 0, sizeof(tx)); ... tx.amount = amountKurus; if (!history_add(bank, &tx))` |
| N21 | 88–91 | `acc->balance = newBalance; acc->transaction_count += 1; if (session->role == ROLE_STANDARD) session->withdrawn += amountKurus;` |
| N22 | 93 | `return TACTIONS_OK;` |

## Variable Definitions, C-Uses, and P-Uses
| Variable | Def Lines | C-Use Lines | P-Use Edges |
|---|---|---|---|
| `expectedOwner` | 47, 50, 54 | — | `(61, T)`, `(61, F)` |
| `amountKurus` | 25 | 75, 83, 91 | `(32, T)`, `(32, F)`, `(67, T)`, `(67, F)`, `(73, T)`, `(73, F)` |
| `fee` | 72 | 75 | `(73, T)`, `(73, F)` |

Note on `expectedOwner` at line 47: `expectedOwner = NULL` is a defensive initialiser. On every feasible path reaching line 61, `session->role` is either `ROLE_STANDARD` (redefined at line 50) or `ROLE_ADMIN` (redefined at line 54), because any other role returns early at line 58. Thus `Def(47)` is killed before any use.

## All-Defs (AD)
| Def | Covered Use | Test case |
|---|---|---|
| `expectedOwner` @ 50 | `(61, F)` | TC-T02 |
| `expectedOwner` @ 54 | `(61, F)` | TC-T05a |
| `amountKurus` @ 25 | `(32, F)` / 75 | TC-T02 |
| `fee` @ 72 | `(73, F)` / 75 | TC-T02 |

## All-C-Uses / Some-P-Uses (ACU+SPU)
| Def | Use (C-Use, or Some-P-Use when no C-Use exists) | Test case |
|---|---|---|
| `expectedOwner` @ 50 | `(61, F)` (Some-P-Use; no C-Use exists) | TC-T02 |
| `expectedOwner` @ 54 | `(61, F)` (Some-P-Use; no C-Use exists) | TC-T05a |
| `amountKurus` @ 25 | 75 (`newBalance`) | TC-T02 |
| `amountKurus` @ 25 | 83 (`tx.amount`) | TC-T02 |
| `amountKurus` @ 25 | 91 (`session->withdrawn`) | TC-T02 |
| `fee` @ 72 | 75 (`newBalance`) | TC-T02 |

## All-P-Uses / Some-C-Uses (APU+SCU)
| Def | P-Use | Test case |
|---|---|---|
| `expectedOwner` @ 50 | `(61, T)` | TC-T07f |
| `expectedOwner` @ 50 | `(61, F)` | TC-T02 |
| `expectedOwner` @ 54 | `(61, T)` | TC-T05b, TC-T05c |
| `expectedOwner` @ 54 | `(61, F)` | TC-T05a |
| `amountKurus` @ 25 | `(32, T)` | TC-T07a, TC-T07b |
| `amountKurus` @ 25 | `(32, F)` | TC-T02 |
| `amountKurus` @ 25 | `(67, T)` | TC-T03b |
| `amountKurus` @ 25 | `(67, F)` | TC-T02, TC-T03c |
| `amountKurus` @ 25 | `(73, T)` | TC-T04a, TC-T17f |
| `amountKurus` @ 25 | `(73, F)` | TC-T02, TC-T04b |
| `fee` @ 72 | `(73, T)` | TC-T04a, TC-T17e |
| `fee` @ 72 | `(73, F)` | TC-T02, TC-T04b |

## All-Uses (AU)
Every feasible `(Def, C-Use)` and `(Def, P-Use)` pair above is covered by `TC-T02`, `TC-T03b`, `TC-T03c`, `TC-T04a`, `TC-T04b`, `TC-T05a`, `TC-T05b`, `TC-T05c`, `TC-T07a`, `TC-T07f`, `TC-T17e`, and `TC-T17f`.

## All-DU-Paths (ADUP)
`tactions_withdrawal` is loop-free, so every DU-pair has at most two simple paths (via `ROLE_STANDARD` N9→N10 vs `ROLE_ADMIN` N11→N12):

| Variable | DU-Path | Test case |
|---|---|---|
| `expectedOwner` | `50 -> 61 (T)` | TC-T07f |
| `expectedOwner` | `50 -> 61 (F)` | TC-T02 |
| `expectedOwner` | `54 -> 61 (T)` | TC-T05b, TC-T05c |
| `expectedOwner` | `54 -> 61 (F)` | TC-T05a |
| `amountKurus` | `25 -> 32 (T)` | TC-T07a |
| `amountKurus` | `25 -> 32 (F) -> ... -> 67 (T)` | TC-T03b |
| `amountKurus` | `25 -> 32 (F) -> ... -> 67 (F) -> 72 -> 73 (T)` (Standard) | TC-T04a |
| `amountKurus` | `25 -> 32 (F) -> ... -> 65 (F) -> 72 -> 73 (T)` (Admin) | TC-T17f |
| `amountKurus` | `25 -> 32 (F) -> ... -> 67 (F) -> 72 -> 73 (F) -> 75 -> 83 -> 91` (Standard) | TC-T02 |
| `amountKurus` | `25 -> 32 (F) -> ... -> 65 (F) -> 72 -> 73 (F) -> 75 -> 83` (Admin) | TC-T05a |
| `fee` | `72 -> 73 (T)` (`acc->balance < fee` and `amountKurus > acc->balance - fee`) | TC-T17e, TC-T04a |
| `fee` | `72 -> 73 (F) -> 75` | TC-T02 |

Coverage achieved across all 5 criteria (AD, ACU+SPU, APU+SCU, AU, ADUP): **100%** of feasible pairs and paths.
