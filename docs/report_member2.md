# Member 2 Test Report — Validation, Money Parsing, Accounts & Test Coordination

## 1. Scope & Responsibilities

- **Owner:** Member 2
- **Source Modules:** `src/validate.c`, `src/money.c`, `src/accounts.c`
- **Unit Test Files:** `tests/unit/test_validate_money.c`, `tests/unit/test_accounts.c`
- **Requirements Covered:**
  - `GR-01`: Account ID format (`00001`–`99999`, leading zeros) and owner name rules (`1`–`20` characters, at least one non-space, no `,`, `"`, `\n`, `\r`, case-sensitive matching)
  - `GR-02`: Money parsing and integer-kuruş conversion (`0`–`99999.99`, optional decimal point with 1–2 fractional digits, no floating-point errors)
  - `FR-04`: Company code validation (`EC`, `CQ`, `FI`)
  - `FR-06`: Account creation (`account_create`)
  - `FR-07`: Account deletion (`account_delete`)
  - `FR-08`: Account disable (`account_disable`)
  - `FR-09`: Account plan change (`account_changeplan`, `SP` → `NP`)
  - `FS-02`: Transaction count updates on successful operations (new account starts at `1`)
  - `GR-06`: Atomicity on rejected operations (all balances, account details, counters, and transaction records remain unchanged)
- **Coordination Responsibilities:**
  - **Regression Testing:** Controlled requirement change (`OWNER_MAX_CHARS: 20 -> 25`) executed on isolated branch `regression/controlled-change`, verified, documented in `docs/regression_report.md`, and reverted on `main`
  - **Random / Robustness Testing:** Fixed-seed (`seed=42`) test coordination across modules

---

## 2. Unit & Black Box Testing

### 2.1 Equivalence Partitioning & Boundary Value Analysis

#### A. Validation & Money Module (`tests/unit/test_validate_money.c`)

| Function | Equivalence Class | Representative Inputs | Expected | Result |
| :--- | :--- | :--- | :--- | :--- |
| `valid_account_id` | Valid 5-digit boundaries | `"00001"`, `"00002"`, `"99998"`, `"99999"` | `1` | PASS |
| `valid_account_id` | Zero / below min | `"00000"` | `0` | PASS |
| `valid_account_id` | Empty / wrong length | `""`, `"1234"`, `"123456"`, `"100000"` | `0` | PASS |
| `valid_account_id` | Non-digit / `NULL` | `"12X45"`, `NULL` | `0` | PASS |
| `valid_owner` | Valid length boundaries | `"A"` (1), `"Al"` (2), `"Ali Veli"`, 19 chars, 20 chars | `1` | PASS |
| `valid_owner` | Empty / whitespace-only | `""`, `"   "`, `"\t"`, `"\t  "` | `0` | PASS |
| `valid_owner` | Above max length | 21 chars (`"abcdefghijklmnopqrstu"`) | `0` | PASS |
| `valid_owner` | Forbidden chars / `NULL` | `"Ali,Veli"`, `"Ali\"Veli"`, `"Ali\nVeli"`, `"Ali\rVeli"`, `NULL` | `0` | PASS |
| `valid_company` | Valid codes | `"EC"`, `"CQ"`, `"FI"` | `1` | PASS |
| `valid_company` | Case / unknown / trailing space / empty / `NULL` | `"ec"`, `"XX"`, `"EC "`, `""`, `NULL` | `0` | PASS |
| `parse_amount` | Valid integer & decimal boundaries | `"0"`, `"0.00"`, `"0.01"`, `"0.05"`, `"12"`, `"12.5"`, `"12.50"`, `"100"`, `"100.5"`, `"100.05"`, `"99999"`, `"99999.99"` | `1` (exact kuruş) | PASS |
| `parse_amount` | Malformed / negative / sign / extra decimals | `""`, `"abc"`, `"-1"`, `"-5.00"`, `"+5.00"`, `".50"`, `"12."`, `"100."`, `"12.a"`, `"12.345"`, `"100.123"`, `"12.3x"`, `"12a"` | `0` (`kurus` unchanged) | PASS |
| `parse_amount` | Overflow / above max / `NULL` | `"42949683"`, `"100000"`, `NULL` input, `NULL` output ptr | `0` | PASS |
| `format_money` | Zero & multi-digit kuruş | `0`, `150005` | `"0.00"`, `"1500.05"` | PASS |

#### B. Accounts Module (`tests/unit/test_accounts.c`)

- **Lookup & Usability (`test_find_and_usable`):**
  - Verifies `account_find` and `account_find_const` return `NULL` for `NULL` bank pointers and non-existent IDs (`999`).
  - Verifies deleted accounts (`status == ACCOUNT_DELETED`) remain discoverable by ID so they cannot be reused during the same session.
  - Verifies `account_is_usable` returns `true` only for `ACCOUNT_ACTIVE` accounts and `false` for `NULL`, `ACCOUNT_DISABLED`, and `ACCOUNT_DELETED`.
- **Account Creation — `FR-06` (`test_create`):**
  - Rejects `NULL` arguments (`ACC_ERR_NULL`), standard-role callers (`ACC_ERR_UNAUTHORIZED`), out-of-range IDs (`0`, `ACCOUNT_ID_MAX + 1`), whitespace-only owner names (`ACC_ERR_INVALID_OWNER`), out-of-range balances (`-1`, `BALANCE_MAX + 1`), and duplicate IDs including deleted accounts (`ACC_ERR_DUPLICATE_ID`).
  - Accepts boundary balances (`BALANCE_MIN`, `1`, `BALANCE_MAX - 1`, `BALANCE_MAX`).
  - Confirms created account starts with `status == ACCOUNT_ACTIVE`, `plan == PLAN_SP`, `transaction_count == 1` (`FS-02`), `created_this_session == true`, and `account_is_usable(a) == false`.
- **Account Deletion — `FR-07` (`test_delete`):**
  - Rejects unauthorized callers, missing IDs, already-deleted accounts (`ACC_ERR_ALREADY_DELETED`), case-sensitive owner mismatch (`"ahmet"` vs `"Ahmet"`), and accounts created in the same session (`ACC_ERR_CREATED_THIS_SESSION`).
  - Confirms both `ACCOUNT_ACTIVE` and `ACCOUNT_DISABLED` accounts transition to `ACCOUNT_DELETED` and increment `transaction_count` by `1` (`FS-02`).
- **Account Disable — `FR-08` (`test_disable`):**
  - Rejects unauthorized callers, missing IDs, owner mismatch, same-session accounts, and non-active accounts (`ACC_ERR_NOT_ACTIVE`).
  - Confirms active account transitions to `ACCOUNT_DISABLED` and increments `transaction_count` by `1` (`FS-02`).
- **Plan Change — `FR-09` (`test_changeplan`):**
  - Rejects unauthorized callers, missing IDs, case-sensitive owner mismatch, same-session accounts, disabled accounts, and accounts already on `PLAN_NP` (`ACC_ERR_ALREADY_NP`).
  - Confirms active `PLAN_SP` account transitions to `PLAN_NP` and increments `transaction_count` by `1` (`FS-02`).

### 2.2 Robustness / Shotgun Testing (`seed=42`)

- **Coordinator:** Member 2
- **Configuration:** Fixed PRNG seed (`seed=42`) with automated execution of at least 100 randomized inputs/scenarios across modules.
- **Invariant Checked:** Invalid/rejected operations never crash the program and never mutate balances, statuses, plans, or transaction counts (`GR-06`).
- **Team Integration Note:** Individual module scenarios contributed by all members are executed together under `seed=42` once merged into `main`.

---

## 3. GR-06 Verification (No State Change on Rejection)

- **`money.c` (`parse_amount`):** Before each of the 8 invalid format test cases in `test_money()`, `kurus` is reset to `-1`. Every call returns `0` and asserts `kurus == -1`, proving rejected parsing never mutates the caller's output variable.
- **`accounts.c` (mocked `history_add` failure):**
  - `g_history_should_fail = true` forces `ACC_ERR_HISTORY` across all four mutating commands:
    - `account_create`: `bank.account_count` remains unchanged and `account_find(&bank, 3) == NULL`.
    - `account_delete`: `status` remains `ACCOUNT_ACTIVE` and `transaction_count` remains `2`.
    - `account_disable`: `status` remains `ACCOUNT_ACTIVE`.
    - `account_changeplan`: `plan` remains `PLAN_SP` and `transaction_count` remains `4`.
  - In `test_extra()`, calling `account_disable` and `account_changeplan` on a deleted account returns `ACC_ERR_ALREADY_DELETED` with `g_history_calls == 0`, confirming no transaction log or side effect was triggered.

---

## 4. White Box Testing (Condition & Loop Coverage)

### 4.1 Condition Coverage (Compound Decisions)

| Decision / Function | Atomic Conditions | True / False Exercised | Short-Circuit Notes |
| :--- | :--- | :--- | :--- |
| `parse_amount` null/pointer guard (`src/money.c`) | `s == NULL \|\| out == NULL` | `s == NULL` (T), `s != NULL && out == NULL` (F, T), both non-NULL (F, F) | When `s == NULL`, `out == NULL` is short-circuited and skipped. |
| `valid_owner` forbidden character check (`src/validate.c`) | `c == ',' \|\| c == '"' \|\| c == '\n' \|\| c == '\r'` | Each character tested to trigger `0` (`"Ali,Veli"`, `"Ali\"Veli"`, `"Ali\nVeli"`, `"Ali\rVeli"`) and valid char (`'A'`) evaluates all false | Once an earlier condition matches (e.g., `,`), remaining checks are short-circuited. |

### 4.2 Loop Coverage

| Loop Location | 0 Iterations | 1 Iteration | 2 Iterations | Many Iterations |
| :--- | :--- | :--- | :--- | :--- |
| `valid_owner` character scan loop (`src/validate.c`) | `""` (empty string) | `"A"` (1 char) | `"Al"` (2 chars) | `"abcdefghijklmnopqrst"` (20 chars) |
| `parse_amount` digit parsing loop (`src/money.c`) | `""` / `".50"` (no leading digits) | `"0"` / `"5"` (1 digit) | `"12"` (2 digits) | `"99999.99"` (5 integer + 2 fractional digits) |

---

## 5. Mutation Testing (Member 2 — 3 Mutants)

Baseline: All unit tests pass (`Baseline: all tests pass`).

| Mutant ID | Type | File | Single Intentional Change | Killing Test | Status |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `M2-V` | Value | `include/bank.h` | `OWNER_MAX_CHARS: 20 -> 21` | `test_validate_money.c :: test_owner` (line 28: `valid_owner("abcdefghijklmnopqrstu") == 0`) | Killed |
| `M2-D` | Decision | `src/accounts.c` | Boundary condition change on `BALANCE_MAX` check (`>` → `>=` or equivalent decision mutation rejecting `BALANCE_MAX`) | `test_accounts.c :: test_create` (line 112: `account_create(&bank, &admin_session, 2, "Veli", BALANCE_MAX) == ACC_OK`) | Killed |
| `M2-S` | Statement | `src/accounts.c` | Remove `a->status = ACCOUNT_DISABLED;` in `account_disable` | `test_accounts.c :: test_disable` (line 169: `account_find(&bank, 1)->status == ACCOUNT_DISABLED`) | Killed |

- **Mutation Score (Member 2 scope):** `3 / 3 × 100 = 100%` (0 equivalent mutants, 3 killed).

---

## 6. Regression Testing & Failure Testing

### 6.1 Regression Testing
- Executed and documented in `docs/regression_report.md` on isolated branch `regression/controlled-change`.
- **Controlled Change:** `OWNER_MAX_CHARS` changed from `20` to `25` in `include/bank.h` and `src/validate.c`.
- **Observed Workflow:**
  1. Existing 20/21-char boundary test failed under the new requirement (`FAIL`).
  2. Test updated to 25/26-char boundaries passed (`PASS`).
  3. `main` branch kept the original `20`-character rule and passed (`PASS`).
- **Branch Discipline:** `regression/controlled-change` is intentionally **not** merged into `main` to preserve the original specification.

### 6.2 Failure Testing
- During unit testing and test verification, rejected inputs in `parse_amount` and failed `history_add` calls in `accounts.c` were continuously checked against `GR-06` invariants.
- No unresolved defects remain in `validate.c`, `money.c`, or `accounts.c` on `main`.

---

## 7. Requirements Traceability Matrix (RTM) — Member 2

See also `docs/rtm_member2.md`.

| Rule | Description | Test Cases | Status |
| :--- | :--- | :--- | :--- |
| `GR-01` | Account ID (`00001`–`99999`) & owner name (`1`–`20` chars, no forbidden chars) | `test_validate_money.c :: test_account_id`, `test_owner` | Pass |
| `GR-02` | Money parsing & integer-kuruş conversion (`0`–`99999.99`, max 2 decimals) | `test_validate_money.c :: test_money` | Pass |
| `FR-04` | Company code validation (`EC`, `CQ`, `FI`) | `test_validate_money.c :: test_company` | Pass |
| `FR-06` | `create`: admin only, unique ID, valid bounds, active SP, session lock | `test_accounts.c :: test_create` | Pass |
| `FR-07` | `delete`: admin only, owner match, active/disabled -> deleted | `test_accounts.c :: test_delete` | Pass |
| `FR-08` | `disable`: admin only, owner match, active -> disabled | `test_accounts.c :: test_disable` | Pass |
| `FR-09` | `changeplan`: admin only, owner match, `SP` -> `NP`, reject repeat | `test_accounts.c :: test_changeplan` | Pass |
| `FS-02` | Transaction count increments only on successful operations | `test_accounts.c :: test_create`, `test_delete`, `test_disable`, `test_changeplan` | Pass |
| `GR-06` | Rejected operations & failed `history_add` leave all state unchanged | `test_validate_money.c :: test_money`; `test_accounts.c :: g_history_should_fail`, `test_extra` | Pass |
| `REG-01` | Controlled requirement change (`OWNER_MAX_CHARS: 20 -> 25`) isolated on branch | `regression/controlled-change`, `docs/regression_report.md` | Pass |

---

## 8. Execution Summary

- `tests/unit/test_validate_money.c`: **PASS** (`Tum testler gecti`)
- `tests/unit/test_accounts.c`: **PASS** (`Tum accounts testleri gecti.`)
- `docs/regression_report.md`: **Completed & pushed to `main`**