# Output Coverage

Selection: the outputs of file handling were divided into classes. Small
finite sets (status, plan, command, company, storage result) are covered
completely. For balances and account numbers the limits are tested.
Criterion: every output class appears in at least one passing test.

## accounts.csv
| ID | Output class | Test cases |
|----|--------------|------------|
| OC-A01 | Header only (no accounts) | TC-W12 |
| OC-A02 | Status A and D | TC-W01 |
| OC-A03 | Plan SP and NP | TC-W01 |
| OC-A04 | Ascending order, five-digit numbers | TC-W01, TC-W13 |
| OC-A05 | Lowest and highest balance | TC-W13 |
| OC-A06 | Deleted and empty records not written | TC-W01, TC-W09 |

## transactions.csv
| ID | Output class | Test cases |
|----|--------------|------------|
| OC-T01 | Header only (no changes) | TC-W05 |
| OC-T02 | withdrawal, transfer | TC-W03 |
| OC-T03 | paybill with EC, CQ, FI | TC-W03, TC-W14 |
| OC-T04 | deposit, create | TC-W04 |
| OC-T05 | delete, disable, changeplan (empty fields) | TC-W04 |

## Storage results
| ID | Output class | Test cases |
|----|--------------|------------|
| OC-S01 | STORAGE_OK | TC-L01, TC-W01 |
| OC-S02 | STORAGE_OPEN_ERROR | TC-L04, TC-W06, TC-W15, TC-W16 |
| OC-S03 | STORAGE_FORMAT_ERROR | TC-L05 to L21, TC-L23 to L29 |
| OC-S04 | STORAGE_WRITE_ERROR | TC-W10 (Windows only) |

## Result
Covered: 15 of 15 file and storage output classes.

## CSV output check (tests/output/test_csv_output.c)

| Output | Situation covered | Test |
|---|---|---|
| accounts.csv | Changed plan, disabled account, new account, ascending order | TC-CSV05 |
| transactions.csv | changeplan, disable and create rows; rejected command absent | TC-CSV06 |

Not covered by this check: monetary commands, delete and console output.

## Console output (tests/console)

| Output | Test case |
|---|---|
| Login successful, Already logged in, Invalid session type | admin_session |
| Not logged in, Unknown command, Transaction rejected | admin_session |
| Invalid account number, target account number, company, amount | admin_session |
| Not authorized, Logged out, Transaction successful | standard_session |
| Login rejected, Session cancelled | cancelled_session |
| Cannot load accounts file | missing_file |
| All input prompts, input ending at each prompt | eof_* and admin_money |

Not covered: "Save failed" (needs a file system fault).
