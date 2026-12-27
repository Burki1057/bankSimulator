# Monetary Transactions, Integration, Data Flow, Mutation and Failure Testing (Member 3)

## 1. Design
`src/transactions.c` implements FR-02 (`withdrawal`), FR-03 (`transfer`), FR-04 (`payBill`), and FR-05 (`deposit`) using integer `Kurus` arithmetic and Member 2's `account_find` (`src/accounts.c`).
- Overflow-safe subtraction guards (`amountKurus - fee > BALANCE_MAX - acc->balance` for deposit, `amountKurus > BALANCE_MAX - target->balance` for transfer, and `amountKurus > LIMIT - session->...` for session limits) prevent `long` integer overflow before any state mutation.
- `history_add` is called before updating balances, `transaction_count`, or `Session` counters so `GR-06` holds even on allocation failure.
- Transfers deduct the `SP`/`NP` fee only from the source account and increment `transaction_count` on both source and target accounts (`FS-02`).

## 2. Integration and Gray-Box Testing
Six integration tests (`TC-I01` to `TC-I06` in `tests/integration/test_integration.c`) verify end-to-end data flow across `storage.c`, `validate.c`, `money.c`, `accounts.c`, and `transactions.c`.

Gray-Box test selection rationale:
- Knowledge of `Kurus` integer representation in `bank.h` and `parse_amount` guided boundary tests for `"99999.99"`, `"0.05"`, and `"12.5"` (`TC-I02`).
- Knowledge of `history_add` pre-mutation ordering and `storage_save_session` filtering guided `TC-I03` to confirm rejected transfers never enter `transactions.csv`.
- Knowledge of `Session.paid[company]` array indexing and `BALANCE_MAX` overflow checks guided `TC-I04` and `TC-I02`.

## 3. Acceptance and Shared Random Testing (`seed=42`)
- `tests/acceptance/test_acceptance.c` (`TC-A01` to `TC-A04`): verifies Section 4.3 Ahmet-Mehmet-Ayse end-to-end CSV output, standard session limits (`500.00` / `1000.00` / `2000.00` per company), admin limit exemption with mandatory fees, and EOF abort / all-rejected sessions.
- `tests/random/test_random.c` (`seed=42`, log: `docs/logs/random_test_log.txt`): unified 5-module suite running 1,100 deterministic cases (`test_random_money` 200, `test_random_accounts` 200, `test_random_round_trip` 100, `test_random_broken_file` 100, `test_random_session` 200, `test_random_transactions` 300), verifying full `Bank` and `Session` snapshot invariance on every rejected call (`GR-06`), balance/history invariants, and `ROLE_STANDARD` cumulative `GR-04` session limits on every accepted call.

## 4. White-Box Coverage and Data Flow
| Measure (`src/transactions.c`) | Before new tests (178 lines) | After new tests & `account_find` (171 lines) |
|---|---|---|
| Lines executed | 79.78% (142 of 178) | 97.66% (167 of 171) |
| Branch outcomes taken | 63.48% (113 of 178) | 97.67% (168 of 172) |

Only the 4 `history_add` allocation-failure lines (`86, 158, 237, 328`) remain unexecuted without memory fault injection (`docs/coverage_transactions.md`).

Data flow analysis on `tactions_withdrawal` (`docs/data_flow_member3.md`) covers 3 variables (`expectedOwner` with multiple `Def`s at lines 47, 50, 54; `amountKurus`; `fee`) and satisfies all 5 criteria (`All-Defs`, `All-C-Uses/Some-P-Uses`, `All-P-Uses/Some-C-Uses`, `All-Uses`, `All-DU-Paths`) at 100% of feasible paths.

## 5. Consolidated Team Mutation Testing (All 12 Mutants)
Full live `mutation.ps1` output is saved in `docs/mutation_all_results.txt`.

| Member | Initial Score (Phase A) | Final Score (Phase B) | Source / Notes |
|---|---|---|---|
| Member 1 (`M1-V`, `M1-D`, `M1-S`) | 3 / 3 (100%) | 3 / 3 (100%) | `docs/mutation_member1_results.txt`; all 3 killed in `mutation.ps1` |
| Member 2 (`M2-V`, `M2-D`, `M2-S`) | 3 / 3 (100%) | 2 / 2 valid killed (`M2-S` INVALID on Windows CRLF) | `docs/mutation_member2_results.txt` (3/3); in live `mutation.ps1`, `M2-S.json` `\n` fails to match CRLF in `src/accounts.c` |
| Member 3 (`M3-V`, `M3-D`, `M3-S`) | 2 / 3 (66.7%, `M3-D` survived) | 3 / 3 (100%) | `docs/mutation_member3_results.txt`; `M3-D` killed by `TC-T15b` |
| Member 4 (`M4-V`, `M4-D`, `M4-S`) | Not recorded separately | 3 / 3 (100%) | `docs/report_member4.md`; all 3 killed in `mutation.ps1` |
| **Live `mutation.ps1` Total** | **—** | **11 / 11 valid killed (100% of valid; `M2-S` INVALID on CRLF)** | `docs/mutation_all_results.txt` |

## 6. Consolidated Team Failure Testing (`F-M1`–`F-M4`)
| ID | Module | Defect | Fix | Status |
|---|---|---|---|---|
| `F-M1-01` | `src/storage.c` | Second load appended accounts again | Reset `account_count` before loading | Fixed (`TC-L22`) |
| `F-M1-02` | `src/storage.c` | Empty record (`ACCOUNT_NONE`) saved as disabled | Save only active and disabled accounts | Fixed (`TC-W09`) |
| `F-M2-01` | `src/accounts.c` | `initial_balance > BALANCE_MAX` boundary (`M2-D`) | Keep strict `>` comparison | Verified (`test_create`) |
| `F-M2-02` | `src/accounts.c` | Missing `transaction_count++` on disable (`M2-S`) | Increment `transaction_count` on `ACCOUNT_DISABLED` | Verified (`test_disable`) |
| `F-M2-03` | `src/validate.c` | Owner length upper bound `len <= 20` (`M2-V`) | Enforce `len <= 20` | Verified (`test_owner`) |
| `F-M3-01` | `src/transactions.c` | `tactions_calculateFee` used placeholder 100/200 | Use `FEE_SP` (5L) and `FEE_NP` (10L) | Fixed (`TC-T01`, `TC-T02`, `TC-T06`) |
| `F-M3-02` | `src/transactions.c` | `memset(&tx, 0, sizeof(&tx))` zeroed pointer size | Use `sizeof(tx)` across all 4 functions | Fixed (`TC-T02`, `-Wsizeof-pointer-memaccess`) |
| `F-M3-03` | `src/transactions.c` | `created_this_session` vs `ACCOUNT_DISABLED` ordering | Check `created_this_session` before `ACCOUNT_DISABLED` | Fixed (`TC-T07d..e`, `TC-T18f..g`, `TC-T19d..e`, `TC-T20d..j`) |
| `F-M3-04` | `src/transactions.c` | Decision mutant `M3-D` survived Phase A | Added exact `PAYBILL_LIMIT` (`200000L`) test `TC-T15b` | Killed (`3/3` M3) |
| `F-M4-*` | `src/session.c`, `src/main.c` | No `F-M4-*` defect records committed in `docs/` yet | Pending Member 4 | Pending |
