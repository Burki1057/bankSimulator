# Software Quality Assurance Final Project Report — C11 Banking Simulator

**Course:** Software Quality Assurance  
**Repository:** `Burki1057/bankSimulator` (`main` final submission snapshot)

### Team Members

| Role | Full Name | Student ID | GitHub Handle |
|---|---|---|---|
| Member 1 | Belkız Özmüş | 439187 | `belkizozmus` |
| Member 2 | Selma Kaplan | 439173 | `selma-kaplan` |
| Member 3 | Burak Öztürk | 439186 | `Burki1057` |
| Member 4 | Şifa Sarısakal | 443763 | `Sifa-sarisakal` |

**Member Responsibilities:**  
- **Member 1 (Belkız Özmüş — `belkizozmus`):** File Handling, Storage, Output Coverage, Basic Block Coverage, Automation (`storage.c`, `run_tests.ps1`, `run_console_tests.ps1`, `coverage.ps1`, `mutation.ps1`)  
- **Member 2 (Selma Kaplan — `selma-kaplan`):** Input Validation, Money Parsing, Account Management, Condition & Loop Coverage, Regression & Random Testing Coordination (`validate.c`, `money.c`, `accounts.c`)  
- **Member 3 (Burak Öztürk — `Burki1057`):** Monetary Transactions, Integration/Gray-Box Testing, Acceptance Testing, Data Flow Coverage, Mutation & Failure Consolidation (`transactions.c`, `run_m3_tests.ps1`)  
- **Member 4 (Şifa Sarısakal — `Sifa-sarisakal`):** Session Management, Console UI, System Testing, Path Coverage (`session.c`, `main.c`)  

---

## 1. Executive Summary & Project Requirements

The Banking Simulator is a C11 command-line application that processes `standard` and `admin` banking sessions against persistent CSV storage (`data/accounts.csv` and `transactions.csv`). Quality assurance was driven from specification to delivery using Requirements Traceability Matrices (RTM), Black-Box Equivalence Partitioning (EP), Boundary Value Analysis (BVA), Output Coverage, fixed-seed Random/Shotgun testing (`seed=42`), Gray-Box Integration, White-Box Coverage (Statement, Decision, Basic Block, Condition, Loop, Path, Data Flow), 12-mutant Mutation Testing, Controlled-Change Regression Testing, and Failure Testing.

### 1.1 Functional, General & File Specification Requirements

| Group | IDs | Summary of Specification Rules |
|---|---|---|
| **Functional** | `FR-01` – `FR-10` | `FR-01` Login (`standard` with owner name, `admin` without); `FR-02` Withdrawal; `FR-03` Transfer; `FR-04` PayBill (`EC`, `CQ`, `FI`); `FR-05` Deposit (immediate balance update); `FR-06` Create account (admin only, starts `ACTIVE`/`SP`, `transaction_count=1`, locked until next session); `FR-07` Delete account (admin only, ID not reused in session); `FR-08` Disable account (admin only); `FR-09` Change plan (`SP` -> `NP`, admin only); `FR-10` Logout & save. |
| **General** | `GR-01` – `GR-06` | `GR-01` 5-digit account IDs (`00001`–`99999`), owner `1`–`20` UTF-8 chars (no `,`, `"`, `\n`, `\r`, case-sensitive); `GR-02` Positive amounts (`0.00`–`99999.99`, max 2 decimals, integer `Kurus`); `GR-03` Balances within `[0.00, 99,999.99 TL]`, inactive/deleted accounts rejected; `GR-04` Standard session limits excluding fees (`500.00` withdrawal, `1,000.00` transfer, `2,000.00` per company payBill), Admin exempt; `GR-05` Fees (`SP = 0.05 TL`, `NP = 0.10 TL`) charged to both Standard and Admin; `GR-06` Rejected operations leave all balances, counters, session state, and history unchanged. |
| **File Spec** | `FS-01` – `FS-03` | `FS-01` Load/save `accounts.csv` in ascending 5-digit ID order (`A`/`D`, deleted omitted, all-or-nothing atomic load/save); `FS-02` `transaction_count` increments `+1` on success (`+1` on both source and target for `transfer`); `FS-03` `transactions.csv` records accepted changes in order, with command-specific columns and header-only when empty. |

### 1.2 GR-06 Deterministic Error Priority Order (Spec Section 3.3)

At the console layer (`src/main.c`, `docs/README_konsol.md`), input validation follows: **Session state -> Role authorization -> Account ID format -> Amount/Company format -> Business rules**. Inside the monetary transaction engine (`src/transactions.c`), simultaneous rule violations are evaluated in the following deterministic priority order:

| Priority | Error Code | Guard Condition | Scope |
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
| 14 | `TACTIONS_ERR_HISTORY_ALLOC` | `!history_add(bank, &tx)` (checked before any state mutation so `GR-06` holds on OOM) | All 4 functions |

---

## 2. System Architecture & Modular Design

| Module | Owner | Primary Responsibilities |
|---|---|---|
| `include/bank.h` | Member 1 (shared) | Shared `Kurus` (`long`), `Account`, `Transaction`, `Session`, `Bank` structs, and spec constants (`BALANCE_MAX`, `WITHDRAWAL_LIMIT`, `TRANSFER_LIMIT`, `PAYBILL_LIMIT`, `FEE_SP`, `FEE_NP`). |
| `src/storage.c` | Member 1 | Dynamic `history_add`/`bank_free`, atomic all-or-nothing `storage_load_accounts` (BOM/CRLF tolerant), two-phase `.tmp`/`.bak` `storage_save_session`, sorted `accounts.csv` and `transactions.csv` writers. |
| `src/validate.c` | Member 2 | `valid_account_id` (5 digits, `00001`–`99999`), `valid_owner` (`1`–`20` UTF-8 chars, non-space, no `,`/`"`/`\n`/`\r`), `valid_company` (`EC`, `CQ`, `FI`). |
| `src/money.c` | Member 2 | Exact integer `Kurus` parsing (`parse_amount`) and formatting (`format_money`) without floating-point rounding errors. |
| `src/accounts.c` | Member 2 | `account_find`, `account_is_usable`, `account_create`, `account_delete`, `account_disable`, `account_changeplan`. |
| `src/transactions.c` | Member 3 | `tactions_calculateFee`, `tactions_withdrawal`, `tactions_deposit`, `tactions_payBill`, `tactions_transfer` with subtraction-based overflow guards and `history_add`-first atomicity. |
| `src/session.c` & `src/main.c` | Member 4 | `session_login`, `session_logout`, `session_is_admin`, and line-oriented console CLI loop (`EOF` without `logout` cancels without saving). |

### 2.1 Specification Section 4.3 Worked Example (`TC-A01`)
Starting from `00001,Ahmet,A,1500.00,SP,0`, `00002,Mehmet,A,300.00,NP,0`, `00003,Ayse,D,50.00,SP,0` in a `standard` session for `Ahmet`:
1. `withdrawal 00001 200.00` -> `TACTIONS_OK` (balance `1299.95`, `tx=1`, `withdrawn=200.00`).
2. `withdrawal 00001 300.01` -> `TACTIONS_ERR_SESSION_LIMIT` (`200.00 + 300.01 > 500.00`; `GR-06` preserves `1299.95`, `tx=1`, `history_count=1`).
3. `transfer 00001 00002 100.00` -> `TACTIONS_OK` (`00001` `1199.90`, `tx=2`; `00002` `400.00`, `tx=1`).
4. `paybill 00001 EC 50.00` -> `TACTIONS_OK` (`00001` `1149.85`, `tx=3`).
5. `logout` -> writes sorted `accounts.csv` (`1149.85`, `400.00`, `50.00`) and 3-row `transactions.csv`.

---

## 3. Agile/XP Teamwork & Quality Assurance Practices

- **Trello Task Board (`bank`):** Work was tracked across 4 member lists (`Belkız 1`, `Selma 2`, `Burak 3`, `Şifa 4`).
- **Git Branching & Peer-Review Matrix:** Features were developed on dedicated branches (`feat/storage-automation`, `feat/validation-accounts`, `feat/accounts`, `test/coverage-mutation`, `feat/transactions`, `Sifa-sarisakal-patch-1`) and integrated into `main` via peer-reviewed PRs:
  - `PR #2`, `#4`, `#6`–`#10`, `#13`, `#16`, `#17`, `#20`, `#21` (Belkız) -> reviewed & approved by Selma (`selma-kaplan`).
  - `PR #12`, `#19`, `#22` (Selma) -> reviewed & approved by Burak (`Burki1057`).
  - `PR #14` (Şifa) -> reviewed & approved by Belkız (`belkizozmus`).
  - `PR #15`, `#23` (`1917b23` — Burak) -> reviewed & approved by Selma & Şifa, merged into `main`.
  - `PR #24` (`fb59662` — Şifa), `PR #25` (`e44aaaa` — Belkız, root `README.md`), `PR #26` (`4bb4dd6` — Belkız, `docs/team_evidence.md`), `PR #28` (`a9fbb1a` — Belkız, single-command `run_tests.ps1`) -> merged into `main`.
  - `regression/controlled-change` -> isolated branch intentionally left unmerged.
- **Team Evidence & Task Board:** Full PR list, Trello board snapshot, and commit counts are documented in `docs/team_evidence.md`, `docs/evidence/pull_requests.png`, and `docs/evidence/trello_board.png`.
- **Pair Programming Status:** Cross-member interface co-design (`include/bank.h`, `account_find` integration, unified `tests/random/test_random.c`, and console-to-storage wiring) and PR reviews were completed collaboratively; however, formal `Co-authored-by` pair-programming commits are not present in Git history.

---

## 4. Test Strategy & Systematic Black-Box Testing

Following `docs/test_plan.md`, testing spans 4 levels:
- **Unit, Integration, Acceptance, Random & CSV (`run_tests.ps1`):** `run_tests.ps1` executes all **11** C test binaries (`7` unit suites, `test_integration`, `test_acceptance`, `test_random`, `test_csv_output`) plus **12** automated console suites (`tests/console/*`) in a single command (`docs/logs/unit_test_log.txt`). `run_m3_tests.ps1` independently runs the 4 Member 3 suites (`docs/logs/m3_tests_log.txt`). Individual member test records are documented in `docs/test_records_member1.md`, `docs/test_records_member3.md`, `docs/report_member2.md` (§2.1), and `docs/system_tests_member4.md`.
- **System & Console:** `ST-01..ST-08` (`docs/system_tests_member4.md`, Linux GCC 13) plus `12` automated Windows console suites (`tests/console/*` via `run_console_tests.ps1`: `admin_money`, `admin_session`, `cancelled_session`, `missing_file`, `standard_session`, and 7 `eof_*` cases).
- **Historical Member Docs:** Early milestone drafts in `docs/report_member4.md`, `docs/rtm_member4.md`, and `docs/test_plan.md` were updated during pre-submission audit on behalf of offline Member 4 (`Sifa-sarisakal`) to match the verified final state on `main`.

### 4.1 Consolidated Functionality Coverage & RTM Summary

| Member | RTM File | Total Rules | Exercised | Pass | Fail | Notes |
|---|---|---|---|---|---|---|
| Member 1 | `docs/rtm_member1.md` | 14 | 14 / 14 (100%) | 14 | 0 | `FS-01..03`, `GR-06` |
| Member 2 | `docs/rtm_member2.md` | 10 | 10 / 10 (100%) | 10 | 0 | `GR-01`, `GR-02`, `FR-04`, `FR-06..09`, `FS-02`, `GR-06`, `REG-01` |
| Member 3 | `docs/rtm_member3.md` | 25 | 25 / 25 (100%) | 25 | 0 | `FR-02..05`, `FR-06.1`, `GR-03..06`, `FS-02.2`, `FS-03.1/4/5` |
| Member 4 | `docs/rtm_member4.md` | 8 | 8 / 8 (100%) | 8 | 0 | `FR-01`, `FR-10`, `FS-01`, `Roles`, `GR-04`, `EOF` |
| **Total** | **All 4 RTMs** | **57** | **57 / 57 (100%)** | **57** | **0** | **100% of `FR-01..10`, `GR-01..06`, `FS-01..03` exercised** |

### 4.2 Input Coverage & Shared Random / Shotgun Testing (`seed=42`)
- **EP & BVA:** Covered across `00000`/`00001`/`99999` IDs, `1`/`20`/`21`-char owners, `0.00`/`0.05`/`99999.99`/`100000.00` amounts, and exact `500.00`/`1000.00`/`2000.00` session limits (`+0.01` rejection).
- **Random / Shotgun Suite (`tests/random/test_random.c`, `docs/logs/random_test_log.txt`):**
  - **Seed & Generator:** Fixed seed `42` via C `srand(42)` / `rand()`.
  - **Total Scenarios:** `1,100` (`test_random_money`: 200, `test_random_accounts`: 200, `test_random_round_trip`: 100, `test_random_broken_file`: 100, `test_random_session`: 200, `test_random_transactions`: 300).
  - **Invariants Checked:** `GR-06` full `Bank`/`Session` `memcmp` snapshot invariance on every rejected call, `FS-03` `history_count == prev_hist + 1` on success, `GR-03` balance bounds `[0, 9999999]`, `GR-04` standard limits, `FS-01` sorted round-trip & malformed CSV rejection.
  - **Reproducible Failures:** `0` (`1,100 / 1,100` passed).

### 4.3 Output Coverage (`docs/output_coverage.md`)
- **15 / 15** file & storage output classes covered (`OC-A01..A06`, `OC-T01..T05`, `OC-S01..S04`).
- `TC-CSV01..06` and 12 automated console cases (`tests/console/*`) verify all console prompts, error/success messages, and CSV outputs (`"Save failed"` requires filesystem fault injection).

---

## 5. White-Box & Data Flow Testing

### 5.1 Statement & Decision Coverage Across All 7 Modules

| Module | Statement (Lines Executed) | Decision (Branch Outcomes Taken) | Source |
|---|---|---|---|
| `src/accounts.c` | `100.00%` (80 / 80) | `98.48%` (65 / 66) | `docs/coverage_all.md` |
| `src/main.c` | `98.51%` (132 / 134) | `98.08%` (102 / 104) | `docs/coverage_all.md` (PR #28 snapshot) |
| `src/money.c` | `100.00%` (21 / 21) | `100.00%` (22 / 22) | `docs/coverage_all.md` |
| `src/session.c` | `100.00%` (20 / 20) | `83.33%` (20 / 24) | `docs/coverage_all.md` |
| `src/storage.c` | `97.07%` (199 / 205) | `93.42%` (142 / 152) | `docs/coverage_all.md` |
| `src/transactions.c` | `97.66%` (167 / 171) | `97.67%` (168 / 172) | `docs/coverage_all.md` |
| `src/validate.c` | `100.00%` (18 / 18) | `95.00%` (38 / 40) | `docs/coverage_all.md` |
| **Combined 7-Module Total** | **`98.15%` (637 / 649)** | **`96.03%` (557 / 580)** | `docs/coverage_all.md` (PR #28 snapshot) |

*Footnote:* `docs/coverage_all.md` reflects the PR #28 snapshot prior to the pre-submission `src/main.c` (`FR-01`/`FR-10`/`FS-01`) fix. Under live `gcov 16.2.0` after the `src/main.c` fix (with the 12 unmodified `tests/console/*` suites), `src/main.c` measures `95.97%` (`143/149`) lines and `94.74%` (`108/114`) branches (7-module live total: `97.60%` [`650/666`] lines / `95.42%` [`563/590`] branches); the new `has_active_account` rejection path was verified separately via temporary `$env:TEMP` CLI tests. Remaining uncovered branches are documented in `docs/coverage_gaps.md`, `docs/coverage_storage.md`, and `docs/coverage_transactions.md`.

### 5.2 Specialized White-Box Techniques
- **Basic Block Coverage (Member 1, `docs/basic_block_coverage.md`):** `read_line` (`9/9` blocks) and `read_number` (`7/7` blocks) in `src/storage.c` = **100%**.
- **Condition & Loop Coverage (Member 2, `docs/condition_loop_coverage.md`):** `CC-1..CC-6` compound predicates with C short-circuit evaluation analysis + `LC-1..LC-3` (`0, 1, 2, many` iterations; `LC-M01` 0-iteration structurally unreachable).
- **Path Coverage & CFGs (Member 4, `docs/path_coverage_member4.md`):** `session_login` ($V(G)=5$, `5/5` paths) and `session_logout` ($V(G)=2$, `2/2` paths) = **100%**.
- **Data Flow Coverage (Member 3, `docs/data_flow_member3.md`):** `tactions_withdrawal` (`src/transactions.c` lines `15–75`) analyzing `expectedOwner` (multi-`Def` at `34, 37, 41`), `amountKurus`, and `fee`:
  - **All-Defs (AD):** `4/4` (100%)
  - **All-P-Uses (APU):** `12/12` (100%)
  - **All-P-Uses / Some-C-Uses (APU+SCU):** `12/12` (100%)
  - **All-C-Uses / Some-P-Uses (ACU+SPU):** `6/6` (100%, including `expectedOwner` Some-P-Uses)
  - **All-Uses (AU):** `16/16` (100%)
  - **All-DU-Paths (ADUP, additional):** `12/12` (100% of feasible paths; `Def(34)` killed on all paths, line `68` requires OOM fault injection).

---

## 6. Mutation Testing

**Formula:** $\text{Mutation score (\%)} = 100 \times \frac{K}{M - E}$ where $M$ = valid mutants, $E$ = equivalent mutants ($0$), and $K$ = killed mutants.

### 6.1 12-Mutant Catalog & Observable Behavioral Differences

| ID | Type | File | Single Change (`find` -> `replace`) | Killing Test(s) | Observable Difference |
|---|---|---|---|---|---|
| `M1-V` | Value | `src/storage.c` | `header += 3;` -> `header += 2;` | `TC-L03` | UTF-8 BOM not skipped; valid header rejected as format error |
| `M1-D` | Decision | `src/storage.c` | `result > (max - digit) / 10` -> `>=` | `TC-L03` | Exact `99999.99` balance rejected as overflow |
| `M1-S` | Statement | `src/storage.c` | `used[account.id] = true;` -> `;` | `TC-L18` | Duplicate account IDs in `accounts.csv` accepted |
| `M2-V` | Value | `src/validate.c` | `len <= 20` -> `len <= 21` | `test_owner` | 21-char owner name accepted instead of rejected |
| `M2-D` | Decision | `src/accounts.c` | `initial_balance > BALANCE_MAX` -> `>=` | `test_create` | Exact `BALANCE_MAX` rejected on account creation |
| `M2-S` | Statement | `src/accounts.c` | Remove `a->status = ACCOUNT_DISABLED;` on disable | `test_disable`, `TC-CSV05`, `admin_session` | Target account remains `ACCOUNT_ACTIVE` instead of transitioning to `ACCOUNT_DISABLED` |
| `M3-V` | Value | `src/transactions.c:10` | `return FEE_NP;` -> `return FEE_SP;` | `TC-T01`, `TC-T06`, `TC-T08b`, `TC-T19h` | `PLAN_NP` charged `5` kurus instead of `10` kurus (`+0.05 TL` balance) |
| `M3-D` | Decision | `src/transactions.c:177` | `amountKurus > PAYBILL_LIMIT - ...` -> `>=` | `TC-T15b` | Exact `2,000.00 TL` payBill rejected with `SESSION_LIMIT` |
| `M3-S` | Statement | `src/transactions.c:276` | `target->transaction_count += 1;` -> `;` | `TC-T11`, `TC-T20k`, `TC-T20l`, `admin_money` | Transfer target `transaction_count` not incremented (`FS-02`) |
| `M4-V` | Value | `src/session.c` | `role == ROLE_ADMIN` -> `ROLE_STANDARD` | `test_session`, 6 console cases | `session_is_admin` inverted |
| `M4-D` | Decision | `src/session.c` | `!session \|\| session->role != ROLE_NONE` -> `!session` | `test_session` | Double login allowed |
| `M4-S` | Statement | `src/session.c` | `strcpy(session->owner, owner);` -> `(void)0;` | `test_session`, `standard_session` | Standard session owner left empty |

### 6.2 Initial vs Final Mutation Scores

| Member | Initial Score (Phase A) | Final Score (Phase B) | Evidence |
|---|---|---|---|
| Member 1 | `3 / 3` (`100.0%`) | `3 / 3` (`100.0%`) | `docs/mutation_member1_results.txt` |
| Member 2 | `3 / 3` (`100.0%`) | `3 / 3` (`100.0%`) | `docs/mutation_member2_results.txt`, `a8ecba8` |
| Member 3 | `2 / 3` (`66.7%`, `M3-D` survived) | `3 / 3` (`100.0%`, `M3-D` killed by `TC-T15b`) | `docs/mutation_member3_results.txt` |
| Member 4 | Not recorded separately | `3 / 3` (`100.0%`) | `docs/report_member4.md` |
| **Team Total (`mutation.ps1`)** | **—** | **`12 / 12` (`100.0%`)** | `docs/mutation_all_results.txt` |

*Note:* The 12 executable `mutants/*.json` files are the single source of truth. In `2a5b862`, Member 2 aligned `docs/report_member2.md` and `docs/mutation_member2_results.txt` with `M2-D` and `M2-S` (`a->status = ACCOUNT_DISABLED;`), while `M2-V` in `docs/report_member2.md` still notes `include/bank.h` (`mutants/M2-V.json` mutates `src/validate.c`: `len <= 20 -> 21`) and `docs/failure_testing_member2.md` (`F-M2-02`) retains the earlier draft wording.

---

## 7. Continuous Testing (Regression, Failure Testing & Automation)

- **Controlled Requirement Change Regression (`docs/regression_report.md`, `docs/regression_member1.md`):** On isolated branch `regression/controlled-change` (unmerged), `OWNER_MAX_CHARS` was changed from `20` to `25`: existing boundary tests failed (`FAIL`), updated `25`/`26`-char tests passed (`PASS`), and `main` retained `20` (`PASS`).
- **Consolidated Failure Testing (`F-M1`–`F-M4`):**
  - `F-M1-01` (`storage.c`): Second load appended accounts -> fixed (`TC-L22`).
  - `F-M1-02` (`storage.c`): `ACCOUNT_NONE` saved as disabled -> fixed (`TC-W09`).
  - `F-M2-01..03` (`accounts.c`, `validate.c`): `BALANCE_MAX` strict `>`, `a->status = ACCOUNT_DISABLED;` (`mutants/M2-S.json`), `len <= 20` -> verified (`M2-D/S/V` killed).
  - `F-M3-01..04` (`transactions.c`): `FEE_SP`/`FEE_NP` constants, `sizeof(tx)` memset, `created_this_session` before `ACCOUNT_DISABLED`, `M3-D` killed by `TC-T15b`.
  - `F-M4-01..03` (`src/main.c`, `docs/failure_testing_member4.md`): `FR-01` active-account check on standard login, `FR-10` clean exit on `logout`, `FS-01` stop on failed `accounts.csv` load -> fixed during pre-submission audit; `session.c` 0 defects; `LINE_LEN` (`256`) >254-char line split noted.
- **Automation:** `run_tests.ps1` (single command: 11 C suites + 12 console suites), `run_m3_tests.ps1` (4 M3 suites), `coverage.ps1` (`gcov -b -c`), `mutation.ps1` (12/12 mutants).

---

## 8. Findings, Fixes, Limitations & Supporting Artifacts Index

### 8.1 Pre-Submission Fixes & Honest Limitations
1. **Console `FR-01`, `FR-10`, `FS-01` Remediation (`src/main.c`):** Recorded as known limitations in `README.md` and `docs/report_member1.md`; fixed in `src/main.c` on behalf of offline Member 4 during pre-submission audit (standard login requires `>= 1` `ACCOUNT_ACTIVE` account, `logout` exits cleanly, failed `accounts.csv` load stops the program) and verified via temporary `$env:TEMP` CLI tests + `12/12` `tests/console/*` (`docs/failure_testing_member4.md`).
2. **Pair Programming Commits:** Cross-member co-design and PR reviews occurred, but no `Co-authored-by` commit trailers exist in Git history.
3. **Fault-Injection & Two-File Atomic Rename:** Heap OOM (`history_add`) and filesystem I/O error branches require fault injection; `storage_save_session` replaces `accounts.csv` and `transactions.csv` sequentially via `.tmp`/`.bak`.
4. **Line Length Limit (`main.c`):** Inputs >254 characters are split across reads (`LINE_LEN = 256`).
5. **Member 4 Phase A Mutation Score:** Member 4's initial Phase A score was not recorded separately (Final: `3/3 = 100%`).

### 8.2 Supporting Artifacts Index

| Category | Relative Paths |
|---|---|
| **Headers & Sources** | `include/bank.h`, `include/storage.h`, `include/validate.h`, `include/money.h`, `include/accounts.h`, `include/transactions.h`, `include/session.h`; `src/storage.c`, `src/validate.c`, `src/money.c`, `src/accounts.c`, `src/transactions.c`, `src/session.c`, `src/main.c` |
| **Test Suites** | `tests/unit/test_*.c`, `tests/integration/test_integration.c`, `tests/acceptance/test_acceptance.c`, `tests/random/test_random.c`, `tests/output/test_csv_output.c`, `tests/console/*` |
| **Mutants & Scripts** | `mutants/M1-{V,D,S}.json` .. `mutants/M4-{V,D,S}.json`; `run_tests.ps1`, `run_console_tests.ps1`, `run_m3_tests.ps1`, `coverage.ps1`, `mutation.ps1` |
| **Member 1–4 Docs & Team Evidence** | `README.md`, `docs/team_evidence.md`, `docs/evidence/pull_requests.png`, `docs/evidence/trello_board.png`, `docs/report_member{1,2,3,4}.md`, `docs/rtm_member{1,2,3,4}.md`, `docs/test_records_member{1,3}.md`, `docs/failure_testing_member{1,2,3,4}.md`, `docs/coverage_all.md`, `docs/coverage_gaps.md`, `docs/coverage_storage.md`, `docs/coverage_transactions.md`, `docs/basic_block_coverage.md`, `docs/condition_loop_coverage.md`, `docs/data_flow_member3.md`, `docs/path_coverage_member4.md`, `docs/output_coverage.md`, `docs/regression_report.md`, `docs/regression_member1.md`, `docs/system_tests_member4.md`, `docs/test_plan.md`, `docs/README_konsol.md` |
| **Execution & Mutation Logs** | `docs/logs/unit_test_log.txt`, `docs/logs/random_test_log.txt`, `docs/logs/m3_tests_log.txt`, `docs/mutation_member{1,2,3}_results.txt`, `docs/mutation_all_results.txt` |
