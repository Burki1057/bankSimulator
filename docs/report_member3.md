# Monetary Transactions, Integration, Data Flow, Mutation and Failure Testing (Member 3)

## 1. Design
`src/transactions.c` implements FR-02 (`withdrawal`), FR-03 (`transfer`), FR-04 (`payBill`), and FR-05 (`deposit`) using integer `Kurus` arithmetic and Member 2's `account_find` (`src/accounts.c`).
- Overflow-safe subtraction guards (`amountKurus - fee > BALANCE_MAX - acc->balance` for deposit, `amountKurus > BALANCE_MAX - target->balance` for transfer, and `amountKurus > LIMIT - session->...` for session limits) prevent `long` integer overflow before any state mutation.
- `history_add` is called before updating balances, `transaction_count`, or `Session` counters so `GR-06` holds even on allocation failure.
- Transfers deduct the `SP`/`NP` fee only from the source account and increment `transaction_count` on both source and target accounts (`FS-02`).

### 1.1 GR-06 Error Priority Order
When multiple rules fail simultaneously, `src/transactions.c` evaluates guards in this deterministic order:

| Priority | Error Code | Condition | Scope |
|---|---|---|---|
| 1 | `TACTIONS_ERR_NOT_LOGGED_IN` | `!bank \|\| !session \|\| session->role == ROLE_NONE` | All 4 functions |
| 2 | `TACTIONS_ERR_INVALID_COMPANY` | `company` not in `{COMPANY_EC, COMPANY_CQ, COMPANY_FI}` | `payBill` |
| 3 | `TACTIONS_ERR_INVALID_AMOUNT` | `amountKurus <= 0` | All 4 functions |
| 4 | `TACTIONS_ERR_ACCOUNT_NOT_FOUND` | Primary/source account missing, `ACCOUNT_DELETED`, or `ACCOUNT_NONE` | All 4 functions |
| 5 | `TACTIONS_ERR_NEW_ACCOUNT_LOCKED` | Primary/source `created_this_session == true` | All 4 functions |
| 6 | `TACTIONS_ERR_ACCOUNT_DISABLED` | Primary/source `status != ACCOUNT_ACTIVE` | All 4 functions |
| 7 | `TACTIONS_ERR_ROLE_NOT_FOUND` | `session->role` neither `ROLE_STANDARD` nor `ROLE_ADMIN` | All 4 functions |
| 8 | `TACTIONS_ERR_OWNER_MISMATCH` | `!expectedOwner \|\| strcmp(acc->owner, expectedOwner) != 0` | All 4 functions |
| 9 | `TACTIONS_ERR_SAME_ACCOUNT` | `sourceID == targetID` | `transfer` |
| 10 | `TACTIONS_ERR_TARGET_NOT_FOUND` -> `NEW_ACCOUNT_LOCKED` -> `ACCOUNT_DISABLED` | Target missing/`DELETED`/`NONE`, then `target->created_this_session`, then `target->status != ACCOUNT_ACTIVE` | `transfer` |
| 11 | `TACTIONS_ERR_SESSION_LIMIT` | `ROLE_STANDARD` cumulative `amountKurus > LIMIT - session->...` | `withdrawal`, `payBill`, `transfer` |
| 12 | `TACTIONS_ERR_INSUFFICIENT_FUNDS` | `balance < fee \|\| amountKurus > balance - fee` (`deposit`: `amountKurus < fee && balance < fee - amountKurus`) | All 4 functions |
| 13 | `TACTIONS_ERR_BALANCE_OVERFLOW` | `amountKurus - fee > BALANCE_MAX - acc->balance` (`deposit`) or `amountKurus > BALANCE_MAX - target->balance` (`transfer`) | `deposit`, `transfer` |
| 14 | `TACTIONS_ERR_HISTORY_ALLOC` | `!history_add(bank, &tx)` (evaluated before any state mutation so `GR-06` holds on OOM) | All 4 functions |

## 2. Integration and Gray-Box Testing
Six integration tests (`TC-I01` to `TC-I06` in `tests/integration/test_integration.c`) verify end-to-end data flow across `storage.c`, `validate.c`, `money.c`, `accounts.c`, and `transactions.c`.

Gray-Box test selection rationale:
- Knowledge of `Kurus` integer representation in `bank.h` and `parse_amount` guided boundary tests for `"99999.99"`, `"0.05"`, and `"12.5"` (`TC-I02`).
- Knowledge of `history_add` pre-mutation ordering and `storage_save_session` filtering guided `TC-I03` to confirm rejected transfers never enter `transactions.csv`.
- Knowledge of `Session.paid[company]` array indexing and `BALANCE_MAX` overflow checks guided `TC-I04` and `TC-I02`.

## 3. Acceptance and Shared Random Testing (`seed=42`)
- `tests/acceptance/test_acceptance.c` (`TC-A01` to `TC-A04`): verifies Section 4.3 Ahmet-Mehmet-Ayse end-to-end CSV output (including the `300.01 TL` second-withdrawal `TACTIONS_ERR_SESSION_LIMIT` rejection and `GR-06` state invariance), standard session limits (`500.00` / `1000.00` / `2000.00` per company), admin limit exemption with mandatory fees, and EOF abort / all-rejected sessions.
- `tests/random/test_random.c` (shared 5-module suite):
  - **Fixed seed & generator:** `42`, C standard library PRNG `rand()` seeded via `srand(42)`.
  - **Total scenarios:** `1,100` (`200` `money`, `200` `accounts`, `200` `storage` [100 round-trip + 100 broken-file], `200` `session`, `300` `transactions`).
  - **Invariants checked:** (a) `GR-06` full `Bank` and `Session` binary snapshot invariance (`memcmp`) on every rejected call, (b) `FS-03` `history_count == prev_hist + 1` on every accepted call, (c) `GR-03` account balances within `[0, 9999999]` kurus (`[0.00, 99,999.99 TL]`), and (d) `GR-04` standard session cumulative limits (`withdrawn <= 50000L`, `transferred <= 100000L`, `paid[c] <= 200000L`).
  - **Reproducible failures:** `0` (`1,100 / 1,100` passed).
  - **Evidence logs:** `docs/logs/random_test_log.txt`, `docs/logs/m3_tests_log.txt`, and `docs/test_records_member3.md`.

## 4. White-Box Coverage and Data Flow
| Measure (`src/transactions.c`) | Before new tests (178 lines) | After new tests & `account_find` (171 lines) |
|---|---|---|
| Lines executed | 79.78% (142 of 178) | 97.66% (167 of 171) |
| Branch outcomes taken | 63.48% (113 of 178) | 97.67% (168 of 172) |

Only the 4 `history_add` allocation-failure lines (`68, 128, 193, 271`) remain unexecuted without memory fault injection (`docs/coverage_transactions.md`).

Data flow analysis on `tactions_withdrawal` (`docs/data_flow_member3.md`) covers 3 variables (`expectedOwner` with multiple `Def`s at lines 34, 37, 41; `amountKurus`; `fee`) and satisfies all 5 PDF Section 6.2 criteria (`All-Defs`, `All-P-Uses`, `All-P-Uses/Some-C-Uses`, `All-C-Uses/Some-P-Uses`, `All-Uses`) plus `All-DU-Paths` at 100% of feasible pairs and paths.

## 5. Consolidated Team Mutation Testing (All 12 Mutants)
Full live `mutation.ps1` output is saved in `docs/mutation_all_results.txt`.

**Mutation Score Formula:** `Mutation score (%) = 100 × K / (M - E)` where `M` = valid mutants, `E` = justified equivalent mutants (`0`), and `K` = killed mutants.
- **Member 3 Initial (Phase A):** `M = 3, E = 0, K = 2` -> `100 × 2 / (3 - 0) = 66.7%` (`M3-D` survived)
- **Member 3 Final (Phase B):** `M = 3, E = 0, K = 3` -> `100 × 3 / (3 - 0) = 100.0%`
- **Active Valid Repo Total (`mutation.ps1`):** `M = 12, E = 0, K = 12` -> `100 × 12 / (12 - 0) = 100.0%` (`M2-S` Windows CRLF fix merged via `a8ecba8`)

| Member | Initial Score (Phase A) | Final Score (Phase B) | Source / Notes |
|---|---|---|---|
| Member 1 (`M1-V`, `M1-D`, `M1-S`) | 3 / 3 (100%) | 3 / 3 (100%) | `docs/mutation_member1_results.txt`; all 3 killed in `mutation.ps1` |
| Member 2 (`M2-V`, `M2-D`, `M2-S`) | 3 / 3 (100%) | 3 / 3 (100%) | `docs/mutation_member2_results.txt` and `a8ecba8` (`M2-S.json` Windows CRLF fix) |
| Member 3 (`M3-V`, `M3-D`, `M3-S`) | 2 / 3 (66.7%, `M3-D` survived) | 3 / 3 (100%) | `docs/mutation_member3_results.txt`; `M3-D` killed by `TC-T15b` |
| Member 4 (`M4-V`, `M4-D`, `M4-S`) | Not recorded separately | 3 / 3 (100%) | `docs/report_member4.md`; all 3 killed in `mutation.ps1` |
| **Live `mutation.ps1` Total** | **—** | **12 / 12 valid killed (100.0%)** | `docs/mutation_all_results.txt` |

### 5.1 Member 3 Mutant Observable Behavioral Differences
| Mutant | Type & Location | Single Change (`find` -> `replace`) | Killing Test ID(s) | Observable Behavioral Difference (Original vs Mutant) |
|---|---|---|---|---|
| `M3-V` | Value (`src/transactions.c:10`) | `return FEE_NP;` -> `return FEE_SP;` | `TC-T01`, `TC-T06`, `TC-T08b`, `TC-T19h` | Original charges `10` kurus (`0.10 TL`) on `PLAN_NP` operations; mutant charges `5` kurus (`0.05 TL`), leaving `NP` post-transaction balances `+0.05 TL` too high and returning `5` instead of `10` from `tactions_calculateFee(PLAN_NP)`. |
| `M3-D` | Decision (`src/transactions.c:177`) | `amountKurus > PAYBILL_LIMIT - session->paid[company]` -> `amountKurus >= PAYBILL_LIMIT - session->paid[company]` | `TC-T15b` | Original accepts a `ROLE_STANDARD` bill payment reaching the exact `2,000.00 TL` (`200000` kurus) per-company limit (`TACTIONS_OK`, balance deducted, history recorded); mutant rejects the exact-boundary payment with `TACTIONS_ERR_SESSION_LIMIT` and leaves state unchanged. |
| `M3-S` | Statement (`src/transactions.c:276`) | `target->transaction_count += 1;` -> `;` | `TC-T11`, `TC-T20k`, `TC-T20l` | Original increments both `source->transaction_count` and `target->transaction_count` by `+1` on an accepted transfer (`FS-02`); mutant leaves `target->transaction_count` unchanged (`+0`) while still updating balances and source count. |

## 6. Consolidated Team Failure Testing (`F-M1`–`F-M4`)
| ID | Module | Defect | Fix | Status |
|---|---|---|---|---|
| `F-M1-01` | `src/storage.c` | Second load appended accounts again | Reset `account_count` before loading | Fixed (`TC-L22`) |
| `F-M1-02` | `src/storage.c` | Empty record (`ACCOUNT_NONE`) saved as disabled | Save only active and disabled accounts | Fixed (`TC-W09`) |
| `F-M2-01` | `src/accounts.c` | `initial_balance > BALANCE_MAX` boundary (`M2-D`) | Keep strict `>` comparison | Verified (`test_create`) |
| `F-M2-02` | `src/accounts.c` | `a->status = ACCOUNT_DISABLED;` removal (`mutants/M2-S.json`, updated in `a8ecba8`; Member 2 draft noted `transaction_count++`) | Keep `a->status = ACCOUNT_DISABLED;` and `transaction_count++` on `ACCOUNT_DISABLED` | Verified (`test_disable`, `TC-CSV05`, `admin_session`) |
| `F-M2-03` | `src/validate.c` | Owner length upper bound `len <= 20` (`M2-V`) | Enforce `len <= 20` | Verified (`test_owner`) |
| `F-M3-01` | `src/transactions.c` | `tactions_calculateFee` used placeholder 100/200 | Use `FEE_SP` (5L) and `FEE_NP` (10L) | Fixed (`TC-T01`, `TC-T02`, `TC-T06`) |
| `F-M3-02` | `src/transactions.c` | `memset(&tx, 0, sizeof(&tx))` zeroed pointer size | Use `sizeof(tx)` across all 4 functions | Fixed (`TC-T02`, `-Wsizeof-pointer-memaccess`) |
| `F-M3-03` | `src/transactions.c` | `created_this_session` vs `ACCOUNT_DISABLED` ordering | Check `created_this_session` before `ACCOUNT_DISABLED` | Fixed (`TC-T07d..e`, `TC-T18f..g`, `TC-T19d..e`, `TC-T20d..j`) |
| `F-M3-04` | `src/transactions.c` | Decision mutant `M3-D` survived Phase A | Added exact `PAYBILL_LIMIT` (`200000L`) test `TC-T15b` | Killed (`3/3` M3) |
| `F-M4-01..03` | `src/main.c`, `src/session.c` | `FR-01` active-account check, `FR-10` logout exit, `FS-01` stop on load error (`main.c`); `session.c` 0 defects; `LINE_LEN=256` noted | Fixed in `src/main.c` during pre-submission audit (`docs/failure_testing_member4.md`) | Fixed & Verified |
