# Data Flow Testing: `tactions_withdrawal` (`src/transactions.c`)

## Control-Flow Node Map (`tactions_withdrawal`, lines 15–75)
| Node | Lines | Statement / Predicate |
|---|---|---|
| N1 | 15 | Entry: `tactions_withdrawal(..., amountKurus)` |
| N2 | 18–19 | `if (!bank \|\| !session \|\| session->role == ROLE_NONE)` -> `return TACTIONS_ERR_NOT_LOGGED_IN;` |
| N3 | 21–22 | `if (amountKurus <= 0)` -> `return TACTIONS_ERR_INVALID_AMOUNT;` |
| N4–N7 | 24–32 | `acc = account_find(...)`, not found / `created_this_session` / `ACCOUNT_ACTIVE` guards |
| N8 | 34 | `const char *expectedOwner = NULL;` |
| N9 | 35 | `if (session->role == ROLE_STANDARD)` |
| N10 | 37 | `expectedOwner = session->owner;` |
| N11 | 39 | `else if (session->role == ROLE_ADMIN)` |
| N12 | 41 | `expectedOwner = ownerInput;` |
| N13 | 45 | `else return TACTIONS_ERR_ROLE_NOT_FOUND;` |
| N14 | 48–49 | `if (!expectedOwner \|\| strcmp(acc->owner, expectedOwner) != 0)` -> `return TACTIONS_ERR_OWNER_MISMATCH;` |
| N15 | 51 | `if (session->role == ROLE_STANDARD)` |
| N16 | 53–54 | `if (amountKurus > WITHDRAWAL_LIMIT - session->withdrawn)` -> `return TACTIONS_ERR_SESSION_LIMIT;` |
| N17 | 57 | `Kurus fee = tactions_calculateFee(acc->plan);` |
| N18 | 58–59 | `if (acc->balance < fee \|\| amountKurus > acc->balance - fee)` -> `return TACTIONS_ERR_INSUFFICIENT_FUNDS;` |
| N19 | 60 | `Kurus newBalance = acc->balance - amountKurus - fee;` |
| N20 | 62–68 | `memset(&tx, 0, sizeof(tx)); ... tx.amount = amountKurus; if (!history_add(bank, &tx))` |
| N21 | 70–73 | `acc->balance = newBalance; acc->transaction_count += 1; if (session->role == ROLE_STANDARD) session->withdrawn += amountKurus;` |
| N22 | 75 | `return TACTIONS_OK;` |

## Variable Definitions, C-Uses, and P-Uses
| Variable | Def Lines | C-Use Lines | P-Use Edges |
|---|---|---|---|
| `expectedOwner` | 34, 37, 41 | — | `(48, T)`, `(48, F)` |
| `amountKurus` | 15 | 60, 66, 73 | `(21, T)`, `(21, F)`, `(53, T)`, `(53, F)`, `(58, T)`, `(58, F)` |
| `fee` | 57 | 60 | `(58, T)`, `(58, F)` |

Note on `expectedOwner` at line 34: `expectedOwner = NULL` is a defensive initialiser. On every feasible path reaching line 48, `session->role` is either `ROLE_STANDARD` (redefined at line 37) or `ROLE_ADMIN` (redefined at line 41), because any other role returns early at line 45. Thus `Def(34)` is killed before any use.

## 1. All-Defs (AD)
| Def | Covered Use | Test case |
|---|---|---|
| `expectedOwner` @ 37 | `(48, F)` | TC-T02 |
| `expectedOwner` @ 41 | `(48, F)` | TC-T05a |
| `amountKurus` @ 15 | `(21, F)` / 60 | TC-T02 |
| `fee` @ 57 | `(58, F)` / 60 | TC-T02 |

## 2. All-P-Uses (APU)
| Def | P-Use Edge | Test case |
|---|---|---|
| `expectedOwner` @ 37 | `(48, T)` | TC-T07f |
| `expectedOwner` @ 37 | `(48, F)` | TC-T02 |
| `expectedOwner` @ 41 | `(48, T)` | TC-T05b, TC-T05c |
| `expectedOwner` @ 41 | `(48, F)` | TC-T05a |
| `amountKurus` @ 15 | `(21, T)` | TC-T07a, TC-T07b |
| `amountKurus` @ 15 | `(21, F)` | TC-T02 |
| `amountKurus` @ 15 | `(53, T)` | TC-T03b |
| `amountKurus` @ 15 | `(53, F)` | TC-T02, TC-T03c |
| `amountKurus` @ 15 | `(58, T)` | TC-T04a, TC-T17f |
| `amountKurus` @ 15 | `(58, F)` | TC-T02, TC-T04b |
| `fee` @ 57 | `(58, T)` | TC-T04a, TC-T17e |
| `fee` @ 57 | `(58, F)` | TC-T02, TC-T04b |

## 3. All-P-Uses / Some-C-Uses (APU+SCU)
Every reachable `(Def, P-Use)` pair is covered by the 12 edges in `All-P-Uses` above. Because every feasible `Def` (`expectedOwner @ 37`, `expectedOwner @ 41`, `amountKurus @ 15`, `fee @ 57`) has at least one reachable P-Use, `Some-C-Use` adds no extra mandatory edges; additionally, all C-Uses (`60`, `66`, `73`) are exercised by `TC-T02`.

## 4. All-C-Uses / Some-P-Uses (ACU+SPU)
| Def | Use (C-Use, or Some-P-Use when no C-Use exists) | Test case |
|---|---|---|
| `expectedOwner` @ 37 | `(48, F)` (Some-P-Use; no C-Use exists) | TC-T02 |
| `expectedOwner` @ 41 | `(48, F)` (Some-P-Use; no C-Use exists) | TC-T05a |
| `amountKurus` @ 15 | 60 (`newBalance`) | TC-T02 |
| `amountKurus` @ 15 | 66 (`tx.amount`) | TC-T02 |
| `amountKurus` @ 15 | 73 (`session->withdrawn`) | TC-T02 |
| `fee` @ 57 | 60 (`newBalance`) | TC-T02 |

## 5. All-Uses (AU)
Every feasible `(Def, C-Use)` pair (4/4) and `(Def, P-Use)` pair (12/12) — 16/16 total — is covered by `TC-T02`, `TC-T03b`, `TC-T03c`, `TC-T04a`, `TC-T04b`, `TC-T05a`, `TC-T05b`, `TC-T05c`, `TC-T07a`, `TC-T07f`, `TC-T17e`, and `TC-T17f`.

## 6. Additional Criterion: All-DU-Paths (ADUP)
`tactions_withdrawal` is loop-free, so every DU-pair has at most two simple paths (via `ROLE_STANDARD` N9→N10 vs `ROLE_ADMIN` N11→N12):

| Variable | DU-Path | Test case |
|---|---|---|
| `expectedOwner` | `37 -> 48 (T)` | TC-T07f |
| `expectedOwner` | `37 -> 48 (F)` | TC-T02 |
| `expectedOwner` | `41 -> 48 (T)` | TC-T05b, TC-T05c |
| `expectedOwner` | `41 -> 48 (F)` | TC-T05a |
| `amountKurus` | `15 -> 21 (T)` | TC-T07a |
| `amountKurus` | `15 -> 21 (F) -> ... -> 53 (T)` | TC-T03b |
| `amountKurus` | `15 -> 21 (F) -> ... -> 53 (F) -> 57 -> 58 (T)` (Standard) | TC-T04a |
| `amountKurus` | `15 -> 21 (F) -> ... -> 51 (F) -> 57 -> 58 (T)` (Admin) | TC-T17f |
| `amountKurus` | `15 -> 21 (F) -> ... -> 53 (F) -> 57 -> 58 (F) -> 60 -> 66 -> 73` (Standard) | TC-T02 |
| `amountKurus` | `15 -> 21 (F) -> ... -> 51 (F) -> 57 -> 58 (F) -> 60 -> 66` (Admin) | TC-T05a |
| `fee` | `57 -> 58 (T)` (`acc->balance < fee` and `amountKurus > acc->balance - fee`) | TC-T17e, TC-T04a |
| `fee` | `57 -> 58 (F) -> 60` | TC-T02 |

## Section 6.2 Summary
1. **Test selection method:** Existing Black-Box/BVA unit tests (`TC-T02`–`TC-T07f`) were mapped to DU-pairs and DU-paths first; targeted White-Box tests (`TC-T17e` for `acc->balance < fee` at `(58, T)` and `TC-T17f` for the `ROLE_ADMIN` insufficient-funds DU-path `15 -> 21 (F) -> ... -> 51 (F) -> 57 -> 58 (T)`) were added to close remaining feasible paths.
2. **Completion criterion:** 100% of feasible DU-pairs across all 5 PDF Section 6.2 criteria (`AD`, `APU`, `APU+SCU`, `ACU+SPU`, `AU`) plus 100% of feasible simple DU-paths (`ADUP`).
3. **Coverage achieved:** **100%** of feasible pairs and paths (`AD`: 4/4, `APU`: 12/12, `APU+SCU`: 12/12, `ACU+SPU`: 6/6, `AU`: 16/16, `ADUP`: 12/12).
4. **Justification of exclusions:**
   - *Infeasible (structural):* `Def(expectedOwner) @ 34` (`expectedOwner = NULL`) is killed on every path before line 48 because `session->role` is either `ROLE_STANDARD` (redefined at line 37), `ROLE_ADMIN` (redefined at line 41), or returns `TACTIONS_ERR_ROLE_NOT_FOUND` at line 45. Likewise, `amountKurus @ 15 -> 73` under `ROLE_ADMIN` is structurally infeasible because lines 51 and 72 guard on the identical `session->role == ROLE_STANDARD` predicate.
   - *Fault-injection-dependent (environmental):* Line 68 (`return TACTIONS_ERR_HISTORY_ALLOC;` when `!history_add(bank, &tx)` is true at line 67) requires heap `realloc` out-of-memory fault injection and contains no `Def` or `Use` of `expectedOwner`, `amountKurus`, or `fee`.
