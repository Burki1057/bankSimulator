# Monetary Transactions, Integration, Data Flow and Mutation Testing

## Design
`src/transactions.c` implements FR-02 (`withdrawal`), FR-03 (`transfer`), FR-04 (`payBill`), and FR-05 (`deposit`) using integer `Kurus` arithmetic.
- Overflow-safe bounds check `amountKurus - fee > BALANCE_MAX - acc->balance` (deposit) and `amountKurus > BALANCE_MAX - target->balance` (transfer) before any state mutation.
- `history_add` is called before updating balances, `transaction_count`, or `Session` counters so `GR-06` holds even on allocation failure.
- Transfers deduct the `SP`/`NP` fee only from the source account and increment `transaction_count` on both source and target accounts (`FS-02`).

## Integration and Gray-Box Testing
Six integration tests (`TC-I01` to `TC-I06` in `tests/integration/test_integration.c`) verify end-to-end data flow across `storage.c`, `validate.c`, `money.c`, and `transactions.c`.

Gray-Box test selection rationale:
- Knowledge of `Kurus` integer representation in `bank.h` and `parse_amount` guided boundary tests for `"99999.99"`, `"0.05"`, and `"12.5"` (`TC-I02`).
- Knowledge of `history_add` pre-mutation ordering and `storage_save_session` filtering guided `TC-I03` to confirm rejected transfers never enter `transactions.csv`.
- Knowledge of `Session.paid[company]` array indexing and `BALANCE_MAX` overflow checks guided `TC-I04` and `TC-I02`.

## Acceptance and Random Testing
- `tests/acceptance/test_acceptance.c` (`TC-A01` to `TC-A04`): verifies Section 4.3 Ahmet-Mehmet-Ayse end-to-end CSV output, standard session limits (`500.00` / `1000.00` / `2000.00` per company), admin limit exemption with mandatory fees, and EOF abort / all-rejected sessions.
- `tests/random/test_random.c` (`test_random_transactions`): runs 300 deterministic fixed-seed (`srand(42)`) shotgun operations inside the shared random suite (log: `docs/logs/random_test_log.txt`), verifying full `Bank` and `Session` snapshot invariance on every rejected call (`GR-06`), balance/history invariants, and `ROLE_STANDARD` cumulative `GR-04` session limits on every accepted call.

## White-Box Coverage and Data Flow
| Measure (`src/transactions.c`) | Before new tests (178 lines) | After new tests & `account_find` (171 lines) |
|---|---|---|
| Lines executed | 79.78% (142 of 178) | 97.66% (167 of 171) |
| Branch outcomes taken | 63.48% (113 of 178) | 97.67% (168 of 172) |

Data flow analysis on `tactions_withdrawal` (`docs/data_flow_member3.md`) covers 3 variables (`expectedOwner` with multiple `Def`s at lines 47, 50, 54; `amountKurus`; `fee`) and satisfies all 5 criteria (`All-Defs`, `All-C-Uses/Some-P-Uses`, `All-P-Uses/Some-C-Uses`, `All-Uses`, `All-DU-Paths`) at 100% of feasible paths.

## Mutation Testing
Member 3 created 3 single-change mutants: `M3-V` (`FEE_NP` -> `FEE_SP`), `M3-D` (`>` -> `>=` on `PAYBILL_LIMIT`), and `M3-S` (`target->transaction_count += 1;` -> `;`). In Phase A, `M3-D` survived; adding `TC-T15b` (exact `2000.00 TL` payBill boundary) killed it in Phase B.

| Member / Mutants | Initial Score | Final Score | Status |
|---|---|---|---|
| Member 1 (`M1-V`, `M1-D`, `M1-S`) | 3 / 3 (100%) | 3 / 3 (100%) | Killed (`TC-L03`, `TC-L18`) |
| Member 2 (`M2-V`, `M2-D`, `M2-S`) | Pending | Pending | Pending (Member 2) |
| Member 3 (`M3-V`, `M3-D`, `M3-S`) | 2 / 3 (66.7%) | 3 / 3 (100%) | Killed (`TC-T01`, `TC-T11`, `TC-T15b`) |
| Member 4 (`M4-V`, `M4-D`, `M4-S`) | Pending | Pending | Pending (Member 4) |
| **Active Repository Total** | **5 / 6 (83.3%)** | **6 / 6 (100%)** | **All active mutants killed** |

## Defects Found and Limitations
- Defects `F-M3-01` to `F-M3-04` are recorded in `docs/failure_testing_member3.md`.
- `src/transactions.c` is integrated with Member 2's `account_find` (`src/accounts.c`); only the 4 `history_add` allocation-failure branches remain unexecuted without memory fault injection.
