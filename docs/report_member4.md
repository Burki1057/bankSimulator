# Session and Interface (Member 4)

## Design
`session.c` handles login, logout and the role check. Login is rejected when a session is already open, the role is unknown or a standard user gives an invalid name. Logout clears the role, name and limit counters.
`main.c` reads one input per line, enforces `FR-01` (standard login requires at least one `ACCOUNT_ACTIVE` account matching the owner name), `FS-01` (stops on missing or invalid `data/accounts.csv`), calls the banking modules, saves both CSV files and exits on `logout` (`FR-10`). If input ends (`EOF`) without `logout`, nothing is saved.

## Test strategy
Unit tests for `session.c`, 200 random session cases (`seed=42`), 8 system tests (`ST-01..ST-08`), 12 automated console suites (`tests/console/*`), path coverage of `session_login` and `session_logout`, and 3 mutants (`M4-V`, `M4-D`, `M4-S`).

## Results
| Technique | Result |
|---|---|
| Unit tests (`session.c`) | Pass (`0` failed) |
| Random session cases | 200 of 200 pass (`seed=42`) |
| System & console tests | `ST-01..ST-08` (Linux GCC 13) + 12 of 12 Windows console cases pass |
| Single-command `run_tests.ps1` | All 11 C suites + 12 console cases pass (`0` failed) |
| Path coverage | `session_login` 5/5 paths, `session_logout` 2/2 paths |
| Mutation testing (`mutation.ps1`) | 12 of 12 team mutants killed (`100%`), including 3 of 3 Member 4 mutants (`M4-D`, `M4-S`, `M4-V`; Phase A initial score not recorded separately, Final: 3/3 = 100%) |

## Pre-Submission Fixes & Limitations
- `deposit`, `transfer`, and `paybill` commands, cumulative limits, and the Section 4.3 worked example are fully integrated and verified (`TC-A01`, `TC-A02`, `admin_money`).
- Pre-submission `src/main.c` fixes (`FR-01`, `FR-10`, `FS-01`) were completed on behalf of Member 4 during final specification audit and documented in `docs/failure_testing_member4.md`.
- Known limitation: `LINE_LEN = 256` splits input lines longer than 254 characters across reads.
