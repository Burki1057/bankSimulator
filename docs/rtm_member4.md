# RTM and Functionality Coverage (Member 4)

| Rule | Function | Tests | Status |
|---|---|---|---|
| FR-01 | Login (`admin`, `standard` requiring `>= 1` active account, duplicate login rejected) | `test_session`, `ST-01`, `ST-05`, `cancelled_session`, CLI audit check | Pass |
| FR-10 | Logout, save both CSVs, reset counters, and exit CLI loop | `test_session`, `ST-01`, `ST-07`, `standard_session`, `admin_session` | Pass |
| FS-01 | Missing or corrupt `accounts.csv` reported and stops CLI loop untouched | `missing_file`, CLI audit check | Pass |
| Roles | Admin commands refused for standard user | `ST-04`, `standard_session` | Pass |
| GR-04 | Counters reset at logout | `test_session` | Pass |
| GR-04 | Withdrawal limit (`500.00 TL`) | `ST-06`, `standard_session`, `TC-A01`, `TC-A02` | Pass |
| GR-04 | Transfer (`1,000.00 TL`) and paybill (`2,000.00 TL` per company) limits | `TC-A02`, `TC-T15b`, `TC-T20k`, `admin_money` | Pass |
| End of input | Session cancelled on `EOF` before `logout`, nothing saved | `ST-02`, `cancelled_session`, `eof_*` | Pass |

Functionality coverage: 8 / 8 identified session and CLI rules (100%) are exercised and verified against the specification.

## GR-06 (rejected operations change nothing)
- Rejected login keeps the session unchanged: `test_session`, `test_random_session`.
- Pre-login, unauthorized, and `EOF`-aborted sessions leave `accounts.csv` unchanged: `ST-03`, `admin_session`, `cancelled_session`, `eof_*`.

## Open finding
`main.c` reads at most 255 characters per line (`LINE_LEN = 256`); a longer line is read as several inputs.
See `docs/failure_testing_member4.md` for pre-submission `src/main.c` fixes (`FR-01`, `FR-10`, `FS-01`) and `GR-06` evidence.
