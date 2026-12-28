# Team Records

Repository: github.com/Burki1057/bankSimulator. The figures below come from the history of the `main` branch, taken before pull requests #24 and #25, and from the Trello board `bank`.

## Contributions

| Member | Git author | Commits | Main contributions |
|---|---|---|---|
| 1: Belkiz Ozmus | Belkiz Ozmus | 30 | Shared types (`bank.h`), file handling (`storage.h`, `storage.c`), storage unit tests, CSV output check, console tests, storage random scenarios, test, coverage and mutation scripts, mutants M1, output, statement, decision and basic block coverage, failure and regression records, `README.md` |
| 2: Selma Kaplan | Selma Kaplan | 18 | Validation, money parsing and accounts modules, their unit tests, equivalence partitioning and boundary value tests, random tests, condition and loop coverage, mutants M2, regression report |
| 3: Burak | Burak | 16 | Monetary transactions, unit, integration, acceptance and random tests, data flow analysis, mutants M3, consolidated final report |
| 4: Sifa Sarisakal | Sifa-sarisakal | 18 | Session and console modules, session unit tests, test plan, console rules, system tests, path coverage, mutants M4 |

Each member also wrote traceability rows and a report section for their own part. 2 commits have the author name `unknown`; their messages refer to Member 4. Merge commits are not counted.

## Pull requests

Merged pull requests, taken from the merge commits. "Merged by" is the author of the merge commit, not necessarily the reviewer.

| PR | Branch | Merged by | Merge commit |
|---|---|---|---|
| #2 | `feat/storage-automation` | belkizozmus | `609e88d` |
| #3 | `feat/validation-accounts` | Selma Kaplan | `a875d59` |
| #4 | `feat/storage-automation` | belkizozmus | `014af10` |
| #5 | `feat/validation-accounts` | Selma Kaplan | `43cf476` |
| #6 | `feat/storage-automation` | belkizozmus | `9c2a69b` |
| #7 | `feat/storage-automation` | belkizozmus | `7c3010a` |
| #8 | `feat/storage-automation` | belkizozmus | `19635d0` |
| #9 | `feat/storage-automation` | belkizozmus | `54cb715` |
| #10 | `feat/storage-automation` | belkizozmus | `23fb34c` |
| #11 | `feat/transactions` | Burak | `a8d355a` |
| #12 | `feat/accounts` | Selma Kaplan | `e841baf` |
| #13 | `feat/storage-automation` | belkizozmus | `03ba58d` |
| #14 | `Sifa-sarisakal-patch-1` | Sifa-sarisakal | `fd62b38` |
| #16 | `feat/storage-automation` | belkizozmus | `69ba29b` |
| #17 | `feat/storage-automation` | belkizozmus | `bbadb2c` |
| #18 | `main` | Sifa-sarisakal | `3a3f183` |
| #19 | `test/coverage-mutation` | Selma Kaplan | `3777c49` |
| #20 | `feat/storage-automation` | belkizozmus | `77daebc` |
| #21 | `feat/storage-automation` | belkizozmus | `c4f5eed` |
| #22 | `test/coverage-mutation` | Selma Kaplan | `8ab8185` |
| #23 | `feat/transactions` | Burak | `1917b23` |

Pull requests #24 (console rules update) and #25 (project README and mutation script fix) were merged afterwards.

![Pull request list](evidence/pull_requests.png)

The branch `regression/controlled-change` was used for the controlled requirement change and is intentionally not merged.

## Code review

Review assignment of the team:

| Reviewer | Code reviewed |
|---|---|
| Member 1 | Member 4 |
| Member 2 | Member 1 |
| Member 3 | Member 2 |
| Member 4 | Member 3 |

Approvals are recorded on the GitHub pull requests. The pull request list above shows #19 to #23 and #25 marked as approved.

## Task board

The team tracked its work on the Trello board `bank`, with one list per member: Belkiz 1 (17 cards), Selma 2 (16), Burak 3 (11) and Sifa 4 (17).

![Task board](evidence/trello_board.png)

Cards of Member 1:

- File loading with protection against damaged or missing files (FS-01)
- Sorted saving of accounts and transaction counts (FS-01, FS-02)
- Writing transactions.csv (FS-03)
- Unit tests of storage.c
- One-command test automation
- Output coverage
- Statement and decision coverage
- Basic block coverage
- Three mutants
- Mutant runner script
- Code review of Member 4
- Pair programming with Member 2
- README
- Team records
- GR-06 check and failure testing records
- Random and regression test scenarios
- Traceability rows and report section

## Pair programming

The Git history contains no `Co-authored-by` commits. No pair programming session of Member 1 is recorded.

## Commit history

| Commit | Author | Message |
|---|---|---|
| `0f87c2c` | Burak | docs(report): add consolidated final project report (reports/final_report.md) |
| `c014070` | Burak | refactor(transactions): strip Member 3 comments and resync line numbers and mutation logs |
| `f885776` | Burak | docs(transactions): align Member 3 acceptance test, data flow, RTM, test records, and report with spec |
| `a8ecba8` | Selma Kaplan | fix(mutation): make M2-S single-line for Windows CRLF compatibility |
| `57eed25` | Burak | docs(transactions): merge main, run 12-mutant suite, and consolidate Member 3 report sections |
| `7bf612f` | Selma Kaplan | docs(member2): add failure testing report to main |
| `3b8f598` | Selma Kaplan | docs(member2): add report and RTM files from docs/member2-report |
| `2eafc39` | Selma Kaplan | test(member2): update M2 mutation results with verified kill lines |
| `ee8d1b9` | Belkiz Ozmus | Add regression evidence for owner name limit change |
| `3078327` | Belkiz Ozmus | Update report and matrix, copy console runner for mutants |
| `569e092` | Belkiz Ozmus | Add console tests and measure main.c coverage |
| `b8dbdff` | Belkiz Ozmus | Update coverage with session and new transaction tests |
| `4f65edc` | Belkiz Ozmus | Add random test log and rename storage random test IDs |
| `a98a51c` | Selma Kaplan | docs: add regression test report for OWNER_MAX_CHARS change |
| `7460c9c` | Selma Kaplan | Revert "docs: add regression test report for OWNER_MAX_CHARS change" |
| `e3a0d3d` | Selma Kaplan | docs: add regression test report for OWNER_MAX_CHARS change |
| `a893d97` | Burak | test(random): align transactions random checks and save docs/logs/random_test_log.txt |
| `8486905` | Belkiz Ozmus | Add random storage scenarios |
| `6405300` | unknown | Complete member 4 transaction interface |
| `c73cf64` | unknown | Complete member 4 main interface |
| `a1cd8a5` | Selma Kaplan | test(member2): add random test log and M2 mutation results (3/3 killed) |
| `97d3790` | Burak | refactor(transactions): integrate account_find and shared random test suite |
| `7accdf6` | Sifa-sarisakal | Update report_member4.md |
| `c5c8169` | Sifa-sarisakal | Create report_member4.md |
| `46b1989` | Sifa-sarisakal | Create path_coverage_member4.md |
| `489381d` | Sifa-sarisakal | Create rtm_member4.md |
| `fe5c8a5` | Sifa-sarisakal | Create system_tests_member4.md |
| `204064b` | Sifa-sarisakal | Create README_konsol.md |
| `d668464` | Sifa-sarisakal | Update test_random.c |
| `deb0cc1` | Sifa-sarisakal | Create test_plan.md |
| `f2583b8` | Sifa-sarisakal | Create M4-S.json |
| `8acc100` | Sifa-sarisakal | Create M4-D.json |
| `1c5853b` | Sifa-sarisakal | Create M4-V.json |
| `367d829` | Sifa-sarisakal | Update main.c |
| `5db521d` | Belkiz Ozmus | Document CSV output check |
| `cdf0552` | Sifa-sarisakal | Create main.c |
| `7d0d3b9` | Belkiz Ozmus | Add CSV output check to the test runner |
| `beb4d5f` | Belkiz Ozmus | Update coverage results with accounts module |
| `6066a89` | Belkiz Ozmus | Run random tests and support test doubles in runners |
| `5089e6a` | Selma Kaplan | docs: add condition and loop coverage tables; test: add 0-iteration loop test in accounts |
| `9804ec1` | Burak | docs(transactions): add Turkish explanatory comments and sync line numbers |
| `e37e503` | Sifa-sarisakal | Create test_session.c |
| `0805725` | Burak | docs(transactions): add Member 3 RTM, coverage, data flow, mutation, failure and report docs |
| `20e564f` | Burak | test(transactions): complete branch coverage for deposit, paybill, transfer |
| `db608d2` | Sifa-sarisakal | Update session.h |
| `ee01a9a` | Sifa-sarisakal | Update session.h |
| `d531df7` | Sifa-sarisakal | Create session.h |
| `52aade6` | Sifa-sarisakal | Create session.c |
| `7048265` | Belkiz Ozmus | Add TC-L29 and TC-L30 and update test documents |
| `659575c` | Belkiz Ozmus | Update output coverage and GR-06 test references |
| `c40d9e4` | Belkiz Ozmus | Extend coverage to all modules |
| `0f47c0d` | Belkiz Ozmus | Add test records and unit test log |
| `affd028` | Selma Kaplan | save latest changes |
| `91b31d9` | Selma Kaplan | test(random): add seeded robustness tests for money and accounts |
| `e0d5fa7` | Selma Kaplan | Add EP and BVA tests for money |
| `0de7f02` | Selma Kaplan | Add EP and BVA cases to validate and accounts unit tests |
| `2696af8` | Selma Kaplan | add account unit tests |
| `c6d1b6c` | Burak | test(transactions): add integration, acceptance, and fixed-seed random tests |
| `4ac381b` | Burak | test(transactions): add paybill limit boundary test to kill mutant M3-D |
| `610e105` | Burak | feat(transactions): add deposit, transfer, paybill with unit tests and M3 mutants |
| `a712611` | Burak | transactions withdrawal eklendi |
| `5334c5b` | Selma Kaplan | Add account management (FR-06 to FR-09) |
| `9814f30` | Burak | tranactions testare addded |
| `d2e66ec` | Belkiz Ozmus | Add Member 1 report section |
| `7ebc12f` | Belkiz Ozmus | Add RTM rows for file handling |
| `1bb1e74` | Belkiz Ozmus | Add failure testing and GR-06 records for storage |
| `6c066d0` | Belkiz Ozmus | Add failure testing and GR-06 records for storage |
| `790fdc9` | Belkiz Ozmus | Add mutation script and Member 1 mutants |
| `bcc448a` | Belkiz Ozmus | Add basic block coverage of read_line and read_number |
| `c0156de` | Belkiz Ozmus | Add storage.c coverage script, tests and report |
| `df79327` | Belkiz Ozmus | Add output coverage tests and table |
| `2702238` | Belkiz Ozmus | Add one-command unit test runner |
| `5561f66` | Belkiz Ozmus | Add CSV saving with unit tests |
| `78a4627` | Selma Kaplan | fix (validation,money)handle NULL pointers, reject tabs, prevent amount overflow, and add unit tests |
| `73961f7` | Burak | Add transactions.h interface aligned with bank.h |
| `5cec199` | Belkiz Ozmus | Add accounts.csv loading with unit tests |
| `0d89c5b` | Belkiz Ozmus | Add accounts.csv loading with unit tests |
| `db6166b` | Belkiz Ozmus | Add session history management with unit tests |
| `292b866` | Belkiz Ozmus | Add session history management |
| `7b3b836` | Burak | Add transactions.h interface |
| `604d715` | Selma Kaplan | add money parsing and formatting |
| `778b87c` | Belkiz Ozmus | Add shared bank structures and storage interface |
| `a65ec65` | Selma Kaplan | add input validation for account,owner and company |
| `e528fc5` | Belkiz Ozmus | Create initial project structure |
