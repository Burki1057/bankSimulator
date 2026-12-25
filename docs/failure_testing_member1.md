# Failure Testing and GR-06: src/storage.c

## Defects
| ID | Defect | Test | Fix | Result |
|----|--------|------|-----|--------|
| F-M1-01 | A second load appended the accounts again | TC-L22 | Reset account_count before loading | Failed before the fix, passes after |
| F-M1-02 | An empty record (ACCOUNT_NONE) was saved as disabled | TC-W09 (TC-W11 also fails) | Save only active and disabled accounts | Failed when the fix was reverted, passes with it |

Both defects were found during code review.

## GR-06: rejected operations change nothing
| Situation | Expected | Test cases |
|-----------|----------|------------|
| Invalid accounts.csv | No account stays loaded | TC-L05 to TC-L21, TC-L23 to TC-L26 |
| The second file cannot be written at logout | accounts.csv is unchanged, no temporary file left | TC-W08 |
| The target file cannot be replaced | Old content is kept | TC-W10, TC-W11 |