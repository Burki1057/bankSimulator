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
Storage has 50 unit tests: TC-S01 to S04 (session history), TC-L01 to L30
(loading) and TC-W01 to W16 (saving). Invalid files contain one fault each,
so a failing test points to one check. Code knowledge and coverage results
were used to add tests for branches that had not run. Two random tests
(TC-SR01, TC-SR02) use seed 42. TC-CSV01 to CSV06 compare the saved files of
an admin session with expected files. Twelve console cases compare console
and CSV output of the whole program.

## Automation
run_tests.ps1 starts from a clean build folder, runs the unit, random, CSV
and console tests with one command and writes a log. Each console case runs
in its own empty folder. coverage.ps1 measures coverage and mutation.ps1
runs the mutants.

## Results
| Technique | Criterion | Result |
|---|---|---|
| Storage unit tests | All pass | 50 of 50 pass (Windows, GCC 6.3.0) |
| Console cases | Output equals expected | 12 of 12 pass |
| Statement coverage, storage.c (line based) | All feasible lines | 97.07% of 205 |
| Decision coverage, storage.c (gcov branches) | All feasible outcomes | 93.42% of 152 |
| Statement coverage, all modules (line based) | All feasible lines | 98.02% of 656 |
| Decision coverage, all modules (gcov branches) | All feasible outcomes | 95.90% of 586 |
| Basic block coverage | All blocks of read_line and read_number | 9/9 and 7/7 |
| Mutation testing | All non-equivalent mutants killed | 3 of 3 (100%) |

Not all feasible outcomes were reached. coverage_gaps.md lists every branch
outcome not taken and separates infeasible ones from untested ones.

## Defects found
F-M1-01 (accounts duplicated on a second load) and F-M1-02 (empty record
saved as disabled) were fixed. See failure_testing_member1.md.

## Limitations
- The two files cannot be replaced atomically. If replacing the second one
  fails, the first is already updated.
- If restoring a file fails, its previous content remains in the .bak file.
- Failed file writes and reads are not tested because no fault injection is
  used.
- The console cases cover the messages of the current program. They do not
  test the open review findings on FR-01, FR-10 and FS-01 in main.c.
