# Session and Interface (Member 4)

## Design
session.c handles login, logout and the role check. Login is rejected
when a session is already open, the role is unknown or a standard user
gives an invalid name. Logout clears the role, name and limit counters.
main.c reads one input per line, calls the banking modules and saves the
files at logout. If input ends without logout, nothing is saved.

## Test strategy
Unit tests for session.c, 200 random session cases (seed 42), 8 system
tests, path coverage of session_login and session_logout, and 3 mutants.

## Results
| Technique | Result |
|---|---|
| Unit tests (session) | Pass |
| Random session cases | 200 of 200 pass |
| System tests | 8 of 8 pass |
| Path coverage | session_login 5 paths, session_logout 2 paths |
| Mutation testing | 3 of 3 killed |

Environment: Linux, GCC 13. Mutants were applied one at a time with
session unit tests. To be repeated on Windows with the team scripts.

## Open items
- deposit, transfer and paybill commands are not implemented yet, so
  their limits and the full section 4.3 example are not tested.
- Lines longer than 255 characters are read as several inputs.
- Prompts and messages have to be checked against the specification.