# Requirements Traceability Matrix: Monetary Transactions

Evidence: `docs/test_records_member3.md`, `docs/logs/m3_tests_log.txt`, `docs/logs/random_test_log.txt`.

| Rule | Description | Test cases | Status |
|------|-------------|------------|--------|
| FR-02.1 | Valid withdrawal deducts amount and fee, updates history and session | TC-T02, TC-T04b, TC-T05a, TC-T06, TC-I01, TC-A01, TC-A03 | Pass |
| FR-02.2 | Standard withdrawal enforces 500.00 TL session limit (fees excluded) | TC-T03a, TC-T03b, TC-T03c, TC-A01, TC-A02 | Pass |
| FR-02.3 | Invalid, unauthorized, or insufficient withdrawal is rejected | TC-T04a, TC-T05b, TC-T05c, TC-T07a to TC-T07h, TC-T17a to TC-T17f | Pass |
| FR-03.1 | Valid cross-owner transfer updates both accounts and records target_id | TC-T11, TC-T20l, TC-I03, TC-A01 | Pass |
| FR-03.2 | Standard transfer enforces 1,000.00 TL session limit (fees excluded) | TC-T20k, TC-A02 | Pass |
| FR-03.3 | Self-transfer, missing/disabled/locked source or target is rejected | TC-T12a, TC-T12b, TC-T20a to TC-T20j, TC-T20m, TC-T20n | Pass |
| FR-03.4 | Transfer exceeding target BALANCE_MAX (99,999.99 TL) is rejected | TC-T12c, TC-I03 | Pass |
| FR-04.1 | Valid payBill accepts EC, CQ, FI and records company | TC-T13a to TC-T13c, TC-T19h, TC-I04, TC-A01 | Pass |
| FR-04.2 | Standard payBill enforces 2,000.00 TL limit per company | TC-T14b, TC-T15a, TC-T15b, TC-A02 | Pass |
| FR-04.3 | Invalid company, unauthorized, or insufficient payBill is rejected | TC-T14a, TC-T19a to TC-T19g, TC-T19i, TC-T19j | Pass |
| FR-05.1 | Valid deposit applies immediate post-fee balance update (no session limit) | TC-T08a, TC-T08b, TC-T18k, TC-I01, TC-A03 | Pass |
| FR-05.2 | Deposit underflow (balance + amount < fee) is rejected | TC-T09a, TC-T09b | Pass |
| FR-05.3 | Deposit BALANCE_MAX (99,999.99 TL) ceiling and overflow rejection | TC-T10a, TC-T10b, TC-I02 | Pass |
| FR-06.1 | Accounts created in current session are locked for all commands | TC-T07d, TC-T18f, TC-T19d, TC-T20d, TC-T20i | Pass |
| GR-03.1 | Disabled, deleted, or missing accounts are rejected | TC-T07c, TC-T07e, TC-T17c, TC-T17d, TC-T18e, TC-T18g, TC-T19c, TC-T19e, TC-T20c, TC-T20e, TC-T20h, TC-T20j, TC-I05 | Pass |
| GR-03.2 | Account balances remain within [0.00, 99,999.99 TL] | TC-T04b, TC-T09b, TC-T10a, TC-T10b, TC-T12c, test_random_transactions (tests/random/test_random.c, seed=42; docs/logs/random_test_log.txt) | Pass |
| GR-04.1 | Standard cumulative limits (500/1000/2000 per company) exclude fees | TC-T03c, TC-T15b, TC-T20k, TC-A02, test_random_transactions (tests/random/test_random.c, seed=42; docs/logs/random_test_log.txt) | Pass |
| GR-04.2 | Admin sessions bypass limits without altering session limit counters | TC-T05a, TC-T08b, TC-T19h, TC-T20l, TC-A03 | Pass |
| GR-05.1 | SP (0.05 TL) and NP (0.10 TL) fees apply to both Standard and Admin | TC-T01, TC-T02, TC-T05a, TC-T06, TC-T08a, TC-T08b, TC-T16, TC-T19h, TC-A03 | Pass |
| GR-05.2 | Transfer deducts fee only from source account | TC-T11, TC-T20l, TC-A01 | Pass |
| GR-06.1 | Rejected operations leave balances, counters, session, and history unchanged | TC-T03b to TC-T20n, TC-I02, TC-I03, TC-A01, TC-A02, TC-A04, test_random_transactions (tests/random/test_random.c, seed=42; docs/logs/random_test_log.txt) | Pass |
| FS-02.2 | transaction_count increments +1 on success (both accounts for transfer) | TC-T02, TC-T08a, TC-T11, TC-T15b, TC-T20l, TC-A01 | Pass |
| FS-03.1 | Accepted monetary changes are recorded in order | TC-T02, TC-T11, TC-T15b, TC-I01, TC-A01 | Pass |
| FS-03.4 | Each command populates only its own fields in transactions.csv | TC-I01, TC-I03, TC-I04, TC-A01 | Pass |
| FS-03.5 | Rejected requests are omitted from transactions.csv | TC-I03, TC-A04 | Pass |

## Summary
- **Total rules identified:** 25
- **Rules exercised:** 25 / 25 (100.0%)
- **Pass / Fail counts:** Pass: 25, Fail: 0
- **Gaps:** None within Member 3 monetary transactions scope (`FR-02`–`FR-05`, `FR-06.1` same-session transaction lock, `GR-03`–`GR-06`, `FS-02.2`, `FS-03.1`, `FS-03.4`, `FS-03.5`).
