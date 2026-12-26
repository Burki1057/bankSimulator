# File Handling and Automation

## Design
storage.c keeps file operations separate from the banking rules.
- Money is stored as integer kurus to avoid floating-point rounding errors.
- Loading is all or nothing: one invalid record rejects the whole file and
  reports its line number.
- Saving writes temporary files first. Both must be written before either
  original file is replaced.

Decisions not defined in the specification: a UTF-8 BOM and CRLF line
endings are accepted; empty lines and duplicate account numbers are rejected.

## Test strategy
48 unit tests: TC-S01 to S04 (session history), TC-L01 to L28 (loading),
TC-W01 to W16 (saving). Invalid files contain one fault each, so a failing
test points to one check. Code knowledge and coverage results were used to
add tests for branches that had not run. run_tests.ps1 builds and runs all
unit tests from a clean build folder with one command.

## Results
| Technique | Criterion | Result |
|---|---|---|
| Unit tests | All pass | 48 of 48 pass (Windows, GCC 6.3.0) |
| Statement coverage (line based) | All feasible lines | 97.07% of 205 |
| Decision coverage (gcov branches) | All feasible outcomes | 93.42% of 152 |
| Basic block coverage | All blocks of read_line and read_number | 9/9 and 7/7 |
| Mutation testing | All non-equivalent mutants killed | 3 of 3 (100%) |

The remaining gaps need memory or I/O fault injection, or are infeasible.
Details are in coverage_storage.md.

## Defects found
F-M1-01 (accounts duplicated on a second load) and F-M1-02 (empty record
saved as disabled) were fixed. See failure_testing_member1.md.

## Limitations
- The two files cannot be replaced atomically. If replacing the second one
  fails, the first is already updated.
- If restoring a file fails, its previous content remains in the .bak file.
- System tests comparing console and CSV output are not yet written.