# Failure Testing and GR-06: `src/session.c` and `src/main.c` (Member 4)

## 1. Module Failure Summary
- **`src/session.c`:** No functional defects were observed across unit tests (`tests/unit/test_session.c`), CFG path coverage (`5/5` + `2/2` paths in `docs/path_coverage_member4.md`), `200/200` `seed=42` random session scenarios (`tests/random/test_random.c`), or mutation testing (`M4-V`, `M4-D`, `M4-S` — Phase A not recorded separately; Final: `3/3` killed, `100%`).
- **`src/main.c` (Pre-Submission Audit Fixes):**

| ID | Requirement / Component | Defect Observed | Fix Applied | Verification |
|---|---|---|---|---|
| `F-M4-01` | `FR-01` (`src/main.c: do_login`) | Standard login checked only `valid_owner` format and did not verify `>= 1` `ACCOUNT_ACTIVE` account matching the owner in `data/accounts.csv`. | Added `has_active_account(&bank, name)` check after `storage_load_accounts` and `session_login`; if false, calls `session_logout` and prints `Login rejected`. | Verified via temporary `$env:TEMP` CLI check (rejects missing `"Veli"` and disabled `"Ayse"`, accepts active `"Ahmet"`) + `12/12` `tests/console/*`. |
| `F-M4-02` | `FR-10` (`src/main.c: do_logout`) | Successful `logout` cleared session and saved CSVs but kept the CLI loop open waiting for `EOF`. | Changed `do_logout` to return `bool` (`false` after `Logged out`, `true` on `Not logged in` or `Save failed`) so `main()` exits cleanly on `logout`. | Verified via `$env:TEMP` CLI check (trailing `withdrawal` after `logout` is not executed) + `12/12` `tests/console/*`. |
| `F-M4-03` | `FS-01` (`src/main.c: do_login`) | Failed `storage_load_accounts` printed `Cannot load accounts file` and continued prompting for commands. | Returned `false` on `storage_load_accounts != STORAGE_OK` so the program stops immediately without modifying files. | Verified via `$env:TEMP` CLI check (missing `data/accounts.csv` with `login/admin/logout` stops without printing `Not logged in`) + `missing_file` console suite. |

## 2. Open Observation
- `LINE_LEN` (`256`) in `src/main.c` splits single input lines longer than 254 characters across reads without crashing.

## 3. GR-06: Rejected Operations Change Nothing
| Situation | Expected | Evidence |
|---|---|---|
| Rejected login (`ROLE_NONE`, invalid/empty owner, duplicate login, or no active account) | Session remains `ROLE_NONE` (or previous active session untouched); `accounts.csv` unchanged | `test_session`, `test_random_session` (`memcmp`), `cancelled_session`, `admin_session` |
| Commands before login or unauthorized admin commands in `standard` mode | Prints `Not logged in` / `Not authorized`; no balance, counter, or CSV change | `admin_session`, `standard_session`, `ST-03`, `ST-04` |
| `EOF` before `logout` (at command or any prompt) | Prints `Session cancelled` (when logged in) and leaves both CSVs untouched | `cancelled_session`, `eof_*` (7 suites), `ST-02` |
