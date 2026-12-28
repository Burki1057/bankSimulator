# Test Records: File Handling 

- Level: unit. Component: src/storage.c
- Environment: Windows, GCC 6.3.0
- Command: `powershell -ExecutionPolicy Bypass -File .\run_tests.ps1`
- Actual results come from docs/logs/unit_test_log.txt. "As expected" means every check of that test passed.

## TC-S01: Store the first record

| Field | Value |
|---|---|
| Requirement / component | FS-03, history_add |
| Level / technique | Unit / Black box |
| Preconditions | Empty bank |
| Inputs | Deposit record, account 1, amount 100 |
| Expected | true; count 1; record copied |
| Actual | As expected |
| Verdict | Pass |

## TC-S02: Keep order while the capacity grows

| Field | Value |
|---|---|
| Requirement / component | FS-03, history_add |
| Level / technique | Unit / White box (branch) |
| Preconditions | History has 1 record |
| Inputs | 39 more records, accounts 2-40 |
| Expected | All added in order; count 40; capacity 64 |
| Actual | As expected |
| Verdict | Pass |

## TC-S03: Release the history

| Field | Value |
|---|---|
| Requirement / component | bank_free |
| Level / technique | Unit / Black box |
| Preconditions | History has 40 records |
| Inputs | bank_free |
| Expected | NULL history; count and capacity 0 |
| Actual | As expected |
| Verdict | Pass |

## TC-S04: Second call is safe

| Field | Value |
|---|---|
| Requirement / component | bank_free |
| Level / technique | Unit / Black box |
| Preconditions | History already freed |
| Inputs | bank_free |
| Expected | No crash; history stays empty |
| Actual | As expected |
| Verdict | Pass |

## TC-L01: Load valid records

| Field | Value |
|---|---|
| Requirement / component | FS-01, FS-02 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1500.00,SP,0 and 00003,Ayse,D,50.00,NP,2 |
| Expected | OK; 2 accounts with the same values |
| Actual | As expected |
| Verdict | Pass |

## TC-L02: Header-only file

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | Header only |
| Expected | OK; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L03: BOM, CRLF, maximum values

| Field | Value |
|---|---|
| Requirement / component | FS-01, GR-03 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | BOM + CRLF header; 99999,Ali Can,A,99999.99,SP,0 without final newline |
| Expected | OK; balance 9999999 kurus |
| Actual | As expected |
| Verdict | Pass |

## TC-L04: Missing file

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | File does not exist |
| Inputs | Load |
| Expected | OPEN_ERROR; error line 0 |
| Actual | As expected |
| Verdict | Pass |

## TC-L05: Empty file

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | (empty) |
| Expected | FORMAT_ERROR at line 1; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L06: Wrong header

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | id,owner |
| Expected | FORMAT_ERROR at line 1; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L07: Five fields

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1.00,SP |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L08: Seven fields

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1.00,SP,0,x |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L09: Account number zero

| Field | Value |
|---|---|
| Requirement / component | GR-01 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00000,Ahmet,A,1.00,SP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L10: Name with spaces only

| Field | Value |
|---|---|
| Requirement / component | GR-01 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,(3 spaces),A,1.00,SP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L11: Unknown status

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,X,1.00,SP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L12: One decimal

| Field | Value |
|---|---|
| Requirement / component | FS-01, GR-02 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1.5,SP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L13: Balance above the maximum

| Field | Value |
|---|---|
| Requirement / component | GR-03 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,100000.00,SP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L14: Very large balance (32-bit overflow)

| Field | Value |
|---|---|
| Requirement / component | GR-03 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,42949683.00,SP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L15: Unknown plan

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1.00,XP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L16: Negative count

| Field | Value |
|---|---|
| Requirement / component | FS-02 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1.00,SP,-1 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L17: Count too large

| Field | Value |
|---|---|
| Requirement / component | FS-02 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1.00,SP,99999999999999999999 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L18: Duplicate account number

| Field | Value |
|---|---|
| Requirement / component | FS-01, GR-01 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,... then 00001,Ayse,... |
| Expected | FORMAT_ERROR at line 3; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L19: Empty line

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | Valid record followed by an empty line |
| Expected | FORMAT_ERROR at line 3; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L20: Line longer than the buffer

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | Owner of 300 'A' characters |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L21: Owner bytes exceed the buffer

| Field | Value |
|---|---|
| Requirement / component | GR-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 'A' followed by 80 bytes 0x80 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L22: A second load replaces the list

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Failure test |
| Preconditions | One valid record |
| Inputs | Load the same file twice |
| Expected | 1 account |
| Actual | As expected |
| Verdict | Pass |

## TC-L23: Balance without decimals

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1500,SP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L24: Letter in the decimals

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1.x0,SP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L25: Three decimals

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1.000,SP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L26: Characters after the count

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ahmet,A,1.00,SP,5x |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L27: Zero byte in a record

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | 00001,Ah<NUL>met,A,1.00,SP,0 |
| Expected | FORMAT_ERROR at line 2; 0 accounts |
| Actual | As expected |
| Verdict | Pass |

## TC-L28: error_line may be NULL

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | Wrong header, loaded with error_line = NULL |
| Expected | FORMAT_ERROR; no crash |
| Actual | As expected |
| Verdict | Pass |

## TC-W01: Save sorted accounts

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box |
| Preconditions | Accounts in memory: 00003 Ayse D 50.00 SP 0; 00001 Ahmet A 1149.85 SP 3; 00004 deleted; 00002 Mehmet A 400.00 NP 1 |
| Inputs | Save accounts |
| Expected | Header and 00001, 00002, 00003; 00004 omitted |
| Actual | As expected |
| Verdict | Pass |

## TC-W02: Memory order unchanged

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box |
| Preconditions | After W01 |
| Inputs | Read the first two accounts |
| Expected | Still 3 then 1 |
| Actual | As expected |
| Verdict | Pass |

## TC-W03: Money command rows

| Field | Value |
|---|---|
| Requirement / component | FS-03 |
| Level / technique | Unit / Black box |
| Preconditions | Empty history |
| Inputs | withdrawal 200.00; transfer 100.00 to 00002; paybill 50.00 EC |
| Expected | Rows as in specification section 4.3 |
| Actual | As expected |
| Verdict | Pass |

## TC-W04: Other commands and empty fields

| Field | Value |
|---|---|
| Requirement / component | FS-03 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | History replaced |
| Inputs | deposit 0.05; create 00007 Ali Can 0.00; delete; disable; changeplan |
| Expected | Five rows with unused fields empty; old rows gone |
| Actual | As expected |
| Verdict | Pass |

## TC-W05: No changes

| Field | Value |
|---|---|
| Requirement / component | FS-03 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | Empty history |
| Inputs | Save transactions |
| Expected | Header only |
| Actual | As expected |
| Verdict | Pass |

## TC-W06: Path cannot be opened

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Folder does not exist |
| Inputs | Save accounts |
| Expected | OPEN_ERROR |
| Actual | As expected |
| Verdict | Pass |

## TC-W07: Save the whole session

| Field | Value |
|---|---|
| Requirement / component | FS-01, FS-03 |
| Level / technique | Unit / Black box |
| Preconditions | No output files |
| Inputs | storage_save_session |
| Expected | OK; both files as expected |
| Actual | As expected |
| Verdict | Pass |

## TC-W08: Second file cannot be written

| Field | Value |
|---|---|
| Requirement / component | FS-01, GR-06 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Saved accounts file; balance then changed |
| Inputs | Session save with an invalid history path |
| Expected | OPEN_ERROR; accounts file unchanged; no .tmp file |
| Actual | As expected |
| Verdict | Pass |

## TC-W09: Empty record not written

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Failure test |
| Preconditions | Extra record with ACCOUNT_NONE |
| Inputs | Save accounts |
| Expected | Same three rows as W01 |
| Actual | As expected |
| Verdict | Pass |

## TC-W10: Target file is open (Windows)

| Field | Value |
|---|---|
| Requirement / component | GR-06 |
| Level / technique | Unit / White box (branch) |
| Preconditions | accounts file opened by the test; balance changed |
| Inputs | Save accounts |
| Expected | WRITE_ERROR |
| Actual | As expected |
| Verdict | Pass |

## TC-W11: Old content kept (Windows)

| Field | Value |
|---|---|
| Requirement / component | GR-06 |
| Level / technique | Unit / Black box |
| Preconditions | After W10 |
| Inputs | Read the accounts file |
| Expected | Content unchanged |
| Actual | As expected |
| Verdict | Pass |

## TC-W12: No accounts

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | account_count = 0 |
| Inputs | Save accounts |
| Expected | Header only |
| Actual | As expected |
| Verdict | Pass |

## TC-W13: Lowest and highest values

| Field | Value |
|---|---|
| Requirement / component | GR-01, GR-03 |
| Level / technique | Unit / Black box (boundary value) |
| Preconditions | Accounts 99999 (99999.99) and 00001 (0.00) |
| Inputs | Save accounts |
| Expected | 00001 first; both values exact |
| Actual | As expected |
| Verdict | Pass |

## TC-W14: Other company codes

| Field | Value |
|---|---|
| Requirement / component | FS-03 |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Preconditions | Empty history |
| Inputs | paybill CQ 0.01; paybill FI 2000.00 |
| Expected | Both rows with CQ and FI |
| Actual | As expected |
| Verdict | Pass |

## TC-W15: Path too long

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Path of 599 characters |
| Inputs | Save accounts |
| Expected | OPEN_ERROR |
| Actual | As expected |
| Verdict | Pass |

## TC-W16: Account path fails in session save

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Folder does not exist |
| Inputs | storage_save_session |
| Expected | OPEN_ERROR |
| Actual | As expected |
| Verdict | Pass |

## TC-L29: Data after a zero byte

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / White box (branch) |
| Preconditions | Temporary CSV file, zeroed bank |
| Inputs | A valid record followed by a zero byte and extra characters |
| Expected | FORMAT_ERROR at line 2 |
| Actual | As expected |
| Verdict | Pass |

## TC-L30: error_line is reset on success

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Black box |
| Preconditions | error_line holds 99 |
| Inputs | Header-only file |
| Expected | OK; error_line 0 |
| Actual | As expected |
| Verdict | Pass |

## TC-CSV01 to TC-CSV06: CSV output of an admin session

| Field | Value |
|---|---|
| Requirement / component | FR-06, FR-08, FR-09, FS-01, FS-02, FS-03, GR-06 |
| Level / technique | Automated output comparison / Output coverage |
| Preconditions | Clean build folder; tests/output/input_accounts.csv |
| Inputs | changeplan 00001, disable 00002, create 00003, changeplan 00001 again |
| Expected | Repeated changeplan rejected; saved files equal the expected CSV files |
| Actual | As expected |
| Verdict | Pass |

Check of the comparison itself: with one value in expected_accounts.csv
changed on purpose, TC-CSV05 failed at line 2. After restoring the file
it passed.

## TC-SR01: Random save and load round trip

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Random testing |
| Preconditions | Seed 42, clean build folder |
| Inputs | 100 random banks with 0 to 20 accounts |
| Expected | Loaded accounts equal the saved ones, in ascending order |
| Actual | 100 of 100 as expected |
| Verdict | Pass |

## TC-SR02: Random broken record

| Field | Value |
|---|---|
| Requirement / component | FS-01 |
| Level / technique | Unit / Robustness testing |
| Preconditions | Seed 42, clean build folder |
| Inputs | 100 files with 0 to 9 valid records and one of 8 broken records |
| Expected | FORMAT_ERROR at the broken line, no account loaded |
| Actual | 100 of 100 as expected |
| Verdict | Pass |

## Console cases (tests/console)

| Field | Value |
|---|---|
| Requirement / component | FR-01 to FR-10, FS-01, FS-03, GR-06 |
| Level / technique | System / Output coverage |
| Preconditions | Each case runs in its own empty folder |
| Inputs | input.txt and accounts.csv of the case |
| Expected | expected_output.txt and expected CSV files |
| Actual | 12 of 12 as expected |
| Verdict | Pass |
