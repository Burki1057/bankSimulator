# RTM and Functionality Coverage (Member 4)

| Rule | Function | Tests | Status |
|---|---|---|---|
| FR-01 | Login | test_session, ST-01, ST-05 | Pass |
| FR-10 | Logout and save | test_session, ST-01, ST-07 | Pass |
| Roles | Admin commands refused for standard user | ST-04 | Pass |
| GR-04 | Counters reset at logout | test_session | Pass |
| GR-04 | Withdrawal limit | ST-06 | Pass |
| GR-04 | Transfer and paybill limits | - | Pending |
| End of input | Session cancelled, nothing saved | ST-02 | Pass |

Functionality coverage: login, logout, role check and end of input are tested.
Rule numbers and messages still have to be checked against the specification.

## GR-06 (rejected operations change nothing)
- Rejected login keeps the session unchanged: test_session.
- ST-03 leaves accounts.csv unchanged.

## Open finding
main.c reads at most 255 characters per line; a longer line is read as several inputs.
Found by code reading, not yet tested or fixed.