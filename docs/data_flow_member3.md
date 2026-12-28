# Data Flow Testing: `tactions_withdrawal` (`src/transactions.c`)

## Control-Flow Node Map (`tactions_withdrawal`, lines 25–94)
| Node | Lines | Statement / Predicate |
|---|---|---|
| N1 | 25 | Entry: `tactions_withdrawal(..., amountKurus)` |
| N2 | 28–29 | `if (!bank \|\| !session \|\| session->role == ROLE_NONE)` -> `return TACTIONS_ERR_NOT_LOGGED_IN;` |
| N3 | 32–33 | `if (amountKurus <= 0)` -> `return TACTIONS_ERR_INVALID_AMOUNT;` |
| N4–N7 | 36–46 | `acc = account_find(...)`, not found / `created_this_session` / `ACCOUNT_ACTIVE` guards |
| N8 | 49 | `const char *expectedOwner = NULL;` |
| N9 | 50 | `if (session->role == ROLE_STANDARD)` |
| N10 | 52 | `expectedOwner = session->owner;` |
| N11 | 54 | `else if (session->role == ROLE_ADMIN)` |
| N12 | 56 | `expectedOwner = ownerInput;` |
| N13 | 60 | `else return TACTIONS_ERR_ROLE_NOT_FOUND;` |
| N14 | 63–64 | `if (!expectedOwner \|\| strcmp(acc->owner, expectedOwner) != 0)` -> `return TACTIONS_ERR_OWNER_MISMATCH;` |
| N15 | 67 | `if (session->role == ROLE_STANDARD)` |
| N16 | 69–70 | `if (amountKurus > WITHDRAWAL_LIMIT - session->withdrawn)` -> `return TACTIONS_ERR_SESSION_LIMIT;` |
| N17 | 74 | `Kurus fee = tactions_calculateFee(acc->plan);` |
| N18 | 75–76 | `if (acc->balance < fee \|\| amountKurus > acc->balance - fee)` -> `return TACTIONS_ERR_INSUFFICIENT_FUNDS;` |
| N19 | 77 | `Kurus newBalance = acc->balance - amountKurus - fee;` |
| N20 | 80–86 | `memset(&tx, 0, sizeof(tx)); ... tx.amount = amountKurus; if (!history_add(bank, &tx))` |
| N21 | 88–91 | `acc->balance = newBalance; acc->transaction_count += 1; if (session->role == ROLE_STANDARD) session->withdrawn += amountKurus;` |
| N22 | 93 | `return TACTIONS_OK;` |

## Variable Definitions, C-Uses, and P-Uses
| Variable | Def Lines | C-Use Lines | P-Use Edges |
|---|---|---|---|
| `expectedOwner` | 49, 52, 56 | — | `(63, T)`, `(63, F)` |
| `amountKurus` | 25 | 77, 84, 91 | `(32, T)`, `(32, F)`, `(69, T)`, `(69, F)`, `(75, T)`, `(75, F)` |
| `fee` | 74 | 77 | `(75, T)`, `(75, F)` |

Note on `expectedOwner` at line 49: `expectedOwner = NULL` is a defensive initialiser. On every feasible path reaching line 63, `session->role` is either `ROLE_STANDARD` (redefined at line 52) or `ROLE_ADMIN` (redefined at line 56), because any other role returns early at line 60. Thus `Def(49)` is killed before any use.

## 1. All-Defs (AD)
| Def | Covered Use | Test case |
|---|---|---|
| `expectedOwner` @ 52 | `(63, F)` | TC-T02 |
| `expectedOwner` @ 56 | `(63, F)` | TC-T05a |
| `amountKurus` @ 25 | `(32, F)` / 77 | TC-T02 |
| `fee` @ 74 | `(75, F)` / 77 | TC-T02 |

## 2. All-P-Uses (APU)
| Def | P-Use Edge | Test case |
|---|---|---|
| `expectedOwner` @ 52 | `(63, T)` | TC-T07f |
| `expectedOwner` @ 52 | `(63, F)` | TC-T02 |
| `expectedOwner` @ 56 | `(63, T)` | TC-T05b, TC-T05c |
| `expectedOwner` @ 56 | `(63, F)` | TC-T05a |
| `amountKurus` @ 25 | `(32, T)` | TC-T07a, TC-T07b |
| `amountKurus` @ 25 | `(32, F)` | TC-T02 |
| `amountKurus` @ 25 | `(69, T)` | TC-T03b |
| `amountKurus` @ 25 | `(69, F)` | TC-T02, TC-T03c |
| `amountKurus` @ 25 | `(75, T)` | TC-T04a, TC-T17f |
| `amountKurus` @ 25 | `(75, F)` | TC-T02, TC-T04b |
| `fee` @ 74 | `(75, T)` | TC-T04a, TC-T17e |
| `fee` @ 74 | `(75, F)` | TC-T02, TC-T04b |

## 3. All-P-Uses / Some-C-Uses (APU+SCU)
Every reachable `(Def, P-Use)` pair is covered by the 12 edges in `All-P-Uses` above. Because every feasible `Def` (`expectedOwner @ 52`, `expectedOwner @ 56`, `amountKurus @ 25`, `fee @ 74`) has at least one reachable P-Use, `Some-C-Use` adds no extra mandatory edges; additionally, all C-Uses (`77`, `84`, `91`) are exercised by `TC-T02`.

## 4. All-C-Uses / Some-P-Uses (ACU+SPU)
| Def | Use (C-Use, or Some-P-Use when no C-Use exists) | Test case |
|---|---|---|
| `expectedOwner` @ 52 | `(63, F)` (Some-P-Use; no C-Use exists) | TC-T02 |
| `expectedOwner` @ 56 | `(63, F)` (Some-P-Use; no C-Use exists) | TC-T05a |
| `amountKurus` @ 25 | 77 (`newBalance`) | TC-T02 |
| `amountKurus` @ 25 | 84 (`tx.amount`) | TC-T02 |
| `amountKurus` @ 25 | 91 (`session->withdrawn`) | TC-T02 |
| `fee` @ 74 | 77 (`newBalance`) | TC-T02 |

## 5. All-Uses (AU)
Every feasible `(Def, C-Use)` pair (4/4) and `(Def, P-Use)` pair (12/12) — 16/16 total — is covered by `TC-T02`, `TC-T03b`, `TC-T03c`, `TC-T04a`, `TC-T04b`, `TC-T05a`, `TC-T05b`, `TC-T05c`, `TC-T07a`, `TC-T07f`, `TC-T17e`, and `TC-T17f`.

## 6. Additional Criterion: All-DU-Paths (ADUP)
`tactions_withdrawal` is loop-free, so every DU-pair has at most two simple paths (via `ROLE_STANDARD` N9→N10 vs `ROLE_ADMIN` N11→N12):

| Variable | DU-Path | Test case |
|---|---|---|
| `expectedOwner` | `52 -> 63 (T)` | TC-T07f |
| `expectedOwner` | `52 -> 63 (F)` | TC-T02 |
| `expectedOwner` | `56 -> 63 (T)` | TC-T05b, TC-T05c |
| `expectedOwner` | `56 -> 63 (F)` | TC-T05a |
| `amountKurus` | `25 -> 32 (T)` | TC-T07a |
| `amountKurus` | `25 -> 32 (F) -> ... -> 69 (T)` | TC-T03b |
| `amountKurus` | `25 -> 32 (F) -> ... -> 69 (F) -> 74 -> 75 (T)` (Standard) | TC-T04a |
| `amountKurus` | `25 -> 32 (F) -> ... -> 67 (F) -> 74 -> 75 (T)` (Admin) | TC-T17f |
| `amountKurus` | `25 -> 32 (F) -> ... -> 69 (F) -> 74 -> 75 (F) -> 77 -> 84 -> 91` (Standard) | TC-T02 |
| `amountKurus` | `25 -> 32 (F) -> ... -> 67 (F) -> 74 -> 75 (F) -> 77 -> 84` (Admin) | TC-T05a |
| `fee` | `74 -> 75 (T)` (`acc->balance < fee` and `amountKurus > acc->balance - fee`) | TC-T17e, TC-T04a |
| `fee` | `74 -> 75 (F) -> 77` | TC-T02 |

## Section 6.2 Summary
1. **Test selection method:** Existing Black-Box/BVA unit tests (`TC-T02`–`TC-T07f`) were mapped to DU-pairs and DU-paths first; targeted White-Box tests (`TC-T17e` for `acc->balance < fee` at `(75, T)` and `TC-T17f` for the `ROLE_ADMIN` insufficient-funds DU-path `25 -> 32 (F) -> ... -> 67 (F) -> 74 -> 75 (T)`) were added to close remaining feasible paths.
2. **Completion criterion:** 100% of feasible DU-pairs across all 5 PDF Section 6.2 criteria (`AD`, `APU`, `APU+SCU`, `ACU+SPU`, `AU`) plus 100% of feasible simple DU-paths (`ADUP`).
3. **Coverage achieved:** **100%** of feasible pairs and paths (`AD`: 4/4, `APU`: 12/12, `APU+SCU`: 12/12, `ACU+SPU`: 6/6, `AU`: 16/16, `ADUP`: 12/12).
4. **Justification of exclusions:**
   - *Infeasible (structural):* `Def(expectedOwner) @ 49` (`expectedOwner = NULL`) is killed on every path before line 63 because `session->role` is either `ROLE_STANDARD` (redefined at line 52), `ROLE_ADMIN` (redefined at line 56), or returns `TACTIONS_ERR_ROLE_NOT_FOUND` at line 60. Likewise, `amountKurus @ 25 -> 91` under `ROLE_ADMIN` is structurally infeasible because lines 67 and 90 guard on the identical `session->role == ROLE_STANDARD` predicate.
   - *Fault-injection-dependent (environmental):* Line 86 (`return TACTIONS_ERR_HISTORY_ALLOC;` when `!history_add(bank, &tx)` is true at line 85) requires heap `realloc` out-of-memory fault injection and contains no `Def` or `Use` of `expectedOwner`, `amountKurus`, or `fee`.
