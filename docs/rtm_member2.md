# Requirements Traceability Matrix: Member 2 (Validation, Money & Accounts)

**Scope:** `src/validate.c`, `src/money.c`, `src/accounts.c`  
**Test Suites:** `tests/unit/test_validate_money.c`, `tests/unit/test_accounts.c`  
**Regression Reference:** `docs/regression_report.md` (branch `regression/controlled-change`)

| Rule | Description | Test cases | Status |
|------|-------------|------------|--------|
| GR-01 | Account ID (`00001`–`99999`, preserving leading zeros) and owner name (`1`–`20` chars, >=1 non-space, no `,`, `"`, `\n`, `\r`, case-sensitive) | `test_validate_money.c :: test_account_id`, `test_owner` | Pass |
| GR-02 | Money parsing and integer-kuruş conversion (`0`–`99999.99`, optional decimal point with 1–2 digits, no floating-point rounding errors) and formatting | `test_validate_money.c :: test_money` | Pass |
| FR-04 | Company code validation (`EC`, `CQ`, `FI`) rejecting lowercase, unknown, trailing-space, empty and `NULL` values | `test_validate_money.c :: test_company` | Pass |
| FR-06 | `create`: admin only, unique ID (including deleted IDs), valid owner/balance bounds, active `SP` account, `transaction_count == 1`, rejected for further ops until next session | `test_accounts.c :: test_create` | Pass |
| FR-07 | `delete`: admin only, active or disabled account regardless of balance, case-sensitive owner match, session lock, cannot reuse ID this session | `test_accounts.c :: test_delete` | Pass |
| FR-08 | `disable`: admin only, active -> disabled transition, case-sensitive owner match, session lock, rejects already disabled/deleted accounts | `test_accounts.c :: test_disable` | Pass |
| FR-09 | `changeplan`: admin only, active `SP` -> `NP`, case-sensitive owner match, session lock, rejects repeat change (`ACC_ERR_ALREADY_NP`) | `test_accounts.c :: test_changeplan` | Pass |
| FS-02 | Transaction counts increment only on successful changes (`create` sets count to `1`; rejected calls leave count unchanged — Member 2 scope) | `test_accounts.c :: test_create`, `test_delete`, `test_disable`, `test_changeplan` | Pass |
| GR-06 | Rejected operations and failed `history_add` calls leave all state (`kurus`, `account_count`, `status`, `plan`, `transaction_count`) unchanged with `g_history_calls == 0` where applicable | `test_validate_money.c :: test_money`; `test_accounts.c :: g_history_should_fail`, `test_extra` | Pass |
| REG-01 | Controlled requirement change (`OWNER_MAX_CHARS: 20 -> 25`) executed on isolated branch, verified (FAIL -> PASS), and reverted to `20` on `main` | `regression/controlled-change`, `docs/regression_report.md` | Pass |