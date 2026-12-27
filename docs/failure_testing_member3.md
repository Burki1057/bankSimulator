# Failure Testing and GR-06: src/transactions.c

## Defects
| ID | Defect | Test | Fix | Result |
|---|---|---|---|---|
| F-M3-01 | `tactions_calculateFee` used placeholder 100/200 values instead of `FEE_SP` (5L) and `FEE_NP` (10L) | TC-T01, TC-T02, TC-T06 | Use `FEE_SP` and `FEE_NP` constants from `bank.h` | Failed before fix, passes after |
| F-M3-02 | `memset(&tx, 0, sizeof(&tx))` zeroed pointer size instead of `sizeof(tx)` (caught by GCC `-Wsizeof-pointer-memaccess` and struct checks) | TC-T02 | Use `sizeof(tx)` across all four transaction functions | Fixed and passes |
| F-M3-03 | `created_this_session` (FR-06) vs `ACCOUNT_DISABLED` (GR-03) check ordering aligned with `accounts.c:check_target` | TC-T07d, TC-T07e, TC-T18f, TC-T18g, TC-T19d, TC-T19e, TC-T20d, TC-T20e, TC-T20i, TC-T20j | Check `created_this_session` before `status != ACCOUNT_ACTIVE` consistently | Passes |
| F-M3-04 | Decision mutant `M3-D` (`>` to `>=` on `PAYBILL_LIMIT`) survived initial suite | TC-T15a, TC-T15b | Added exact `PAYBILL_LIMIT` (2000.00 TL) boundary test | Survived in Phase A (2/3), killed in Phase B (3/3) |

## GR-06: rejected operations change nothing
| Situation | Expected | Test cases |
|---|---|---|
| Not logged in / invalid role / invalid amount | Balances, counters, session, and history unchanged | TC-T07a, TC-T07b, TC-T07g, TC-T07h, TC-T17a, TC-T17b, TC-T18a to TC-T18d, TC-T19a, TC-T19b, TC-T19f, TC-T20a, TC-T20b, TC-T20f |
| Missing / deleted / locked / disabled account or owner mismatch | Balances, counters, session, and history unchanged | TC-T05b, TC-T05c, TC-T07c to TC-T07f, TC-T12a, TC-T12b, TC-T17c, TC-T17d, TC-T18e to TC-T18j, TC-T19c to TC-T19g, TC-T20c to TC-T20j, TC-I05 |
| Session limit exceeded (500 / 1000 / 2000 per company) | Balances, counters, session, and history unchanged | TC-T03b, TC-T14b, TC-T20k, TC-A02 |
| Insufficient funds (including fee) or BALANCE_MAX overflow | Balances, counters, session, and history unchanged | TC-T04a, TC-T09a, TC-T10a, TC-T12c, TC-T17e, TC-T17f, TC-T19i, TC-T19j, TC-T20m, TC-T20n, TC-I02, TC-I03 |
| Randomized 300-operation shotgun run (shared `tests/random/test_random.c`, `seed=42`; log: `docs/logs/random_test_log.txt`) | Full `Bank` + `Session` snapshot equality on every rejection | test_random_transactions |
