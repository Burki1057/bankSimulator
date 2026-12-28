# Test Plan: Banking System

## Scope
storage, validate, money, accounts, transactions, session, main.

## Levels and owners
- Unit: each member tests their own module
- Integration and acceptance: Member 3
- System: Member 4
- Random and regression: coordinated by Member 2, everyone adds cases

## Techniques
- Black box: EP, BVA, output and functionality coverage
- White box: statement, decision, condition, basic block, loop, path, data flow
- Mutation: 3 mutants per member (value, decision, statement)

## Environment and execution
Windows, GCC. Scripts: `run_tests.ps1` (single command running unit, integration, acceptance, random, CSV output and console tests), `run_m3_tests.ps1`, `run_console_tests.ps1`, `coverage.ps1`, `mutation.ps1`.

## Entry criteria
Code compiles without warnings and initial data is ready.

## Exit criteria
All tests pass, all non-equivalent mutants are killed,
and uncovered paths are explained.

## Risks
Maintaining `GR-06` state atomicity on rejected requests, sequential two-file (`.tmp`/`.bak`) replacement window during `logout`, OOM/filesystem fault-injection branches not reachable without fault injection, and console lines exceeding `LINE_LEN` (`256` bytes).