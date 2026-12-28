# Test Records: Monetary Transactions, Integration, Acceptance, and Random (Member 3)

- Levels & components: Unit (`src/transactions.c` via `tests/unit/test_transactions.c`), Integration & Gray-Box (`tests/integration/test_integration.c`), Acceptance (`tests/acceptance/test_acceptance.c`), Random / Shotgun (`test_random_transactions` in `tests/random/test_random.c`).
- Environment: Windows, GCC 16.2.0 (MinGW-W64).
- Command: `powershell -ExecutionPolicy Bypass -File .\run_m3_tests.ps1`
- Actual results come from `docs/logs/m3_tests_log.txt` (and `docs/logs/random_test_log.txt` for `test_random_transactions`). `"As expected (docs/logs/m3_tests_log.txt)"` means every assertion of that test passed with 0 failures.

---

## Part 1 — Unit Tests (`tests/unit/test_transactions.c`)

### TC-T01: Fee calculation for SP and NP plans
| Field | Value |
|---|---|
| Requirement / component | GR-05.1, `tactions_calculateFee` |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Objective | Verify SP returns `FEE_SP` (`5` kurus) and NP returns `FEE_NP` (`10` kurus) |
| Preconditions | None |
| Inputs | `tactions_calculateFee(PLAN_SP)`, `tactions_calculateFee(PLAN_NP)` |
| Expected | `5L` (`FEE_SP`) and `10L` (`FEE_NP`) |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T02: Standard withdrawal happy path
| Field | Value |
|---|---|
| Requirement / component | FR-02.1, GR-05.1, FS-02.2, FS-03.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box |
| Objective | Verify valid withdrawal deducts amount + SP fee, increments count, updates session and history |
| Preconditions | Active SP account `1` (`Arsenal`, `1500.00 TL`), Standard session (`Arsenal`) |
| Inputs | `accountID=1`, `amountKurus=20000L` (`200.00 TL`) |
| Expected | `TACTIONS_OK`; balance `129995L`, `transaction_count=1`, `session.withdrawn=20000L`, `history_count=1` (`CMD_WITHDRAWAL`, `target_id=0`, `company=COMPANY_NONE`) |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T03a: Withdrawal within session limit
| Field | Value |
|---|---|
| Requirement / component | FR-02.2, `tactions_withdrawal` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Establish initial `200.00 TL` withdrawn in standard session |
| Preconditions | Active SP account `1` (`1500.00 TL`), Standard session (`withdrawn=0`) |
| Inputs | `accountID=1`, `amountKurus=20000L` |
| Expected | `TACTIONS_OK`; `session.withdrawn=20000L` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T03b: Withdrawal exceeding 500.00 TL session limit (+0.01 TL)
| Field | Value |
|---|---|
| Requirement / component | FR-02.2, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify `+0.01 TL` over `WITHDRAWAL_LIMIT` is rejected without altering state |
| Preconditions | After `TC-T03a` (`balance=129995L`, `withdrawn=20000L`) |
| Inputs | `accountID=1`, `amountKurus=30001L` (`300.01 TL`) |
| Expected | `TACTIONS_ERR_SESSION_LIMIT`; `state_unchanged` (`129995L`, `tx=1`, `hist=1`, `withdrawn=20000L`) |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T03c: Withdrawal at exact 500.00 TL session limit (fees excluded)
| Field | Value |
|---|---|
| Requirement / component | FR-02.2, GR-04.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify exact `WITHDRAWAL_LIMIT` (`50000L`) succeeds even when fees push total deduction over `500.00 TL` |
| Preconditions | After `TC-T03b` (`balance=129995L`, `withdrawn=20000L`) |
| Inputs | `accountID=1`, `amountKurus=30000L` (`300.00 TL`) |
| Expected | `TACTIONS_OK`; balance `99990L`, `transaction_count=2`, `session.withdrawn=50000L`, `history_count=2` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T04a: Withdrawal insufficient funds due to SP fee
| Field | Value |
|---|---|
| Requirement / component | FR-02.3, GR-03.2, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify withdrawing full balance fails when `balance - amount < fee` |
| Preconditions | Active SP account `1` (`balance=1000L`) |
| Inputs | `accountID=1`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_INSUFFICIENT_FUNDS`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T04b: Withdrawal leaving exact 0.00 TL balance
| Field | Value |
|---|---|
| Requirement / component | FR-02.1, GR-03.2, `tactions_withdrawal` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify withdrawing `balance - fee` succeeds and leaves `0L` |
| Preconditions | Active SP account `1` (`balance=1000L`, `fee=5L`) |
| Inputs | `accountID=1`, `amountKurus=995L` |
| Expected | `TACTIONS_OK`; balance `0L`, `transaction_count=1`, `session.withdrawn=995L` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T05a: Admin withdrawal above standard limit
| Field | Value |
|---|---|
| Requirement / component | FR-02.1, GR-04.2, GR-05.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box |
| Objective | Verify Admin bypasses `WITHDRAWAL_LIMIT` without updating `session.withdrawn` while paying SP fee |
| Preconditions | Active SP account `1` (`1500.00 TL`), Admin session |
| Inputs | `ownerInput="Arsenal"`, `accountID=1`, `amountKurus=60000L` (`600.00 TL`) |
| Expected | `TACTIONS_OK`; balance `89995L`, `transaction_count=1`, `session.withdrawn=0L` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T05b: Admin withdrawal with wrong ownerInput
| Field | Value |
|---|---|
| Requirement / component | FR-02.3, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Objective | Verify Admin withdrawal rejects mismatched `ownerInput` |
| Preconditions | After `TC-T05a` (`balance=89995L`) |
| Inputs | `ownerInput="WrongOwner"`, `accountID=1`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_OWNER_MISMATCH`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T05c: Admin withdrawal with NULL ownerInput
| Field | Value |
|---|---|
| Requirement / component | FR-02.3, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / White box (branch) |
| Objective | Verify Admin withdrawal rejects `NULL` `ownerInput` |
| Preconditions | After `TC-T05b` (`balance=89995L`) |
| Inputs | `ownerInput=NULL`, `accountID=1`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_OWNER_MISMATCH`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T06: NP plan fee on withdrawal
| Field | Value |
|---|---|
| Requirement / component | GR-05.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box |
| Objective | Verify `PLAN_NP` deducts `10` kurus (`0.10 TL`) fee on withdrawal |
| Preconditions | Active NP account `1` (`1500.00 TL`), Standard session |
| Inputs | `accountID=1`, `amountKurus=10000L` |
| Expected | `TACTIONS_OK`; balance `139990L`, `transaction_count=1` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T07a: Withdrawal zero amount rejected
| Field | Value |
|---|---|
| Requirement / component | FR-02.3, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify `0L` amount is rejected with `GR-06` invariance |
| Preconditions | Clean `setup_env()` |
| Inputs | `amountKurus=0L` |
| Expected | `TACTIONS_ERR_INVALID_AMOUNT`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T07b: Withdrawal negative amount rejected
| Field | Value |
|---|---|
| Requirement / component | FR-02.3, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Objective | Verify negative amount is rejected with `GR-06` invariance |
| Preconditions | Clean `setup_env()` |
| Inputs | `amountKurus=-500L` |
| Expected | `TACTIONS_ERR_INVALID_AMOUNT`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T07c: Withdrawal missing account rejected
| Field | Value |
|---|---|
| Requirement / component | GR-03.1, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box |
| Objective | Verify nonexistent `accountID` returns `TACTIONS_ERR_ACCOUNT_NOT_FOUND` |
| Preconditions | Clean `setup_env()` |
| Inputs | `accountID=999`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_ACCOUNT_NOT_FOUND`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T07d: Withdrawal on newly created account locked
| Field | Value |
|---|---|
| Requirement / component | FR-06.1, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box |
| Objective | Verify `created_this_session=true` locks withdrawal |
| Preconditions | Account `1` with `created_this_session=true` |
| Inputs | `accountID=1`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_NEW_ACCOUNT_LOCKED`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T07e: Withdrawal on disabled account rejected
| Field | Value |
|---|---|
| Requirement / component | GR-03.1, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box |
| Objective | Verify `ACCOUNT_DISABLED` rejects withdrawal |
| Preconditions | Account `1` with `status=ACCOUNT_DISABLED` |
| Inputs | `accountID=1`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_ACCOUNT_DISABLED`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T07f: Withdrawal case-sensitive owner mismatch
| Field | Value |
|---|---|
| Requirement / component | FR-02.3, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box |
| Objective | Verify `"arsenal"` does not match `"Arsenal"` |
| Preconditions | `session.owner="arsenal"`, account owner `"Arsenal"` |
| Inputs | `accountID=1`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_OWNER_MISMATCH`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T07g: Withdrawal without login rejected
| Field | Value |
|---|---|
| Requirement / component | FR-02.3, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / Black box |
| Objective | Verify `ROLE_NONE` returns `TACTIONS_ERR_NOT_LOGGED_IN` |
| Preconditions | `session.role=ROLE_NONE` |
| Inputs | `accountID=1`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_NOT_LOGGED_IN`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T07h: Withdrawal with unknown role rejected
| Field | Value |
|---|---|
| Requirement / component | FR-02.3, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / White box (branch) |
| Objective | Verify invalid `(Role)99` returns `TACTIONS_ERR_ROLE_NOT_FOUND` |
| Preconditions | `session.role=(Role)99` |
| Inputs | `accountID=1`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_ROLE_NOT_FOUND`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T08a: Standard deposit happy path
| Field | Value |
|---|---|
| Requirement / component | FR-05.1, GR-05.1, FS-02.2, `tactions_deposit` |
| Level / technique | Unit / Black box |
| Objective | Verify immediate post-fee balance increase on Standard deposit |
| Preconditions | Active SP account `1` (`1500.00 TL`), Standard session |
| Inputs | `accountID=1`, `amountKurus=10000L` |
| Expected | `TACTIONS_OK`; balance `159995L`, `transaction_count=1`, `history_count=1` (`CMD_DEPOSIT`) |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T08b: Admin deposit with NP fee
| Field | Value |
|---|---|
| Requirement / component | FR-05.1, GR-04.2, GR-05.1, `tactions_deposit` |
| Level / technique | Unit / Black box |
| Objective | Verify Admin deposit on `PLAN_NP` deducts `10` kurus fee |
| Preconditions | Active NP account `2` (`Chelsea`, `500.00 TL`), Admin session |
| Inputs | `ownerInput="Chelsea"`, `accountID=2`, `amountKurus=10000L` |
| Expected | `TACTIONS_OK`; balance `59990L`, `transaction_count=1`, `history_count=2` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T09a: Deposit underflow rejected
| Field | Value |
|---|---|
| Requirement / component | FR-05.2, GR-06.1, `tactions_deposit` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify deposit rejected when `balance + amount < fee` |
| Preconditions | Active SP account `1` (`balance=0L`, `fee=5L`) |
| Inputs | `accountID=1`, `amountKurus=4L` |
| Expected | `TACTIONS_ERR_INSUFFICIENT_FUNDS`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T09b: Deposit exact fee boundary (0.00 TL net)
| Field | Value |
|---|---|
| Requirement / component | FR-05.2, GR-03.2, `tactions_deposit` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify deposit equal to `fee` (`5L`) on `0L` balance succeeds |
| Preconditions | Active SP account `1` (`balance=0L`) |
| Inputs | `accountID=1`, `amountKurus=5L` |
| Expected | `TACTIONS_OK`; balance `0L`, `transaction_count=1` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T10a: Deposit BALANCE_MAX overflow rejected
| Field | Value |
|---|---|
| Requirement / component | FR-05.3, GR-03.2, GR-06.1, `tactions_deposit` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify deposit exceeding `BALANCE_MAX` (`9999999L`) by `1L` is rejected |
| Preconditions | Active SP account `1` (`balance=9999000L`) |
| Inputs | `accountID=1`, `amountKurus=1005L` |
| Expected | `TACTIONS_ERR_BALANCE_OVERFLOW`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T10b: Deposit reaching exact BALANCE_MAX
| Field | Value |
|---|---|
| Requirement / component | FR-05.3, GR-03.2, `tactions_deposit` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify deposit reaching `9999999L` exactly succeeds |
| Preconditions | Active SP account `1` (`balance=9999000L`) |
| Inputs | `accountID=1`, `amountKurus=1004L` |
| Expected | `TACTIONS_OK`; balance `BALANCE_MAX` (`9999999L`), `transaction_count=1` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T11: Cross-owner transfer happy path
| Field | Value |
|---|---|
| Requirement / component | FR-03.1, GR-05.2, FS-02.2, FS-03.1, `tactions_transfer` |
| Level / technique | Unit / Black box |
| Objective | Verify transfer deducts fee from source only and increments both accounts' `transaction_count` |
| Preconditions | Active SP `1` (`1500.00 TL`), Active NP `2` (`500.00 TL`), Standard session (`Arsenal`) |
| Inputs | `sourceID=1`, `targetID=2`, `amountKurus=20000L` |
| Expected | `TACTIONS_OK`; `acc[0]=129995L (tx=1)`, `acc[1]=70000L (tx=1)`, `transferred=20000L`, `history[0]` `CMD_TRANSFER` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T12a: Self-transfer rejected
| Field | Value |
|---|---|
| Requirement / component | FR-03.3, GR-06.1, `tactions_transfer` |
| Level / technique | Unit / Black box |
| Objective | Verify `sourceID == targetID` returns `TACTIONS_ERR_SAME_ACCOUNT` |
| Preconditions | Clean `setup_env()` |
| Inputs | `sourceID=1`, `targetID=1`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_SAME_ACCOUNT`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T12b: Transfer missing target rejected
| Field | Value |
|---|---|
| Requirement / component | FR-03.3, GR-06.1, `tactions_transfer` |
| Level / technique | Unit / Black box |
| Objective | Verify nonexistent `targetID` returns `TACTIONS_ERR_TARGET_NOT_FOUND` |
| Preconditions | Clean `setup_env()` |
| Inputs | `sourceID=1`, `targetID=999`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_TARGET_NOT_FOUND`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T12c: Transfer target BALANCE_MAX overflow rejected
| Field | Value |
|---|---|
| Requirement / component | FR-03.4, GR-03.2, GR-06.1, `tactions_transfer` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify transfer overflowing target `BALANCE_MAX` is rejected |
| Preconditions | Target `2` `balance=9999000L` |
| Inputs | `sourceID=1`, `targetID=2`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_BALANCE_OVERFLOW`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T13a: PayBill to EC company
| Field | Value |
|---|---|
| Requirement / component | FR-04.1, `tactions_payBill` |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Objective | Verify `COMPANY_EC` bill payment updates balance, history, and only `paid[COMPANY_EC]` |
| Preconditions | Active SP account `1` (`5000.00 TL`), Standard session |
| Inputs | `accountID=1`, `company=COMPANY_EC`, `amountKurus=50000L` |
| Expected | `TACTIONS_OK`; balance `449995L`, `paid[EC]=50000L`, `paid[CQ]=0`, `paid[FI]=0` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T13b: PayBill to CQ company (independent limit)
| Field | Value |
|---|---|
| Requirement / component | FR-04.1, `tactions_payBill` |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Objective | Verify `COMPANY_CQ` tracks its own cumulative counter |
| Preconditions | After `TC-T13a` |
| Inputs | `accountID=1`, `company=COMPANY_CQ`, `amountKurus=50000L` |
| Expected | `TACTIONS_OK`; `paid[CQ]=50000L` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T13c: PayBill to FI company (independent limit)
| Field | Value |
|---|---|
| Requirement / component | FR-04.1, `tactions_payBill` |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Objective | Verify `COMPANY_FI` tracks its own cumulative counter |
| Preconditions | After `TC-T13b` |
| Inputs | `accountID=1`, `company=COMPANY_FI`, `amountKurus=50000L` |
| Expected | `TACTIONS_OK`; `paid[FI]=50000L` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T14a: PayBill invalid company rejected
| Field | Value |
|---|---|
| Requirement / component | FR-04.3, GR-06.1, `tactions_payBill` |
| Level / technique | Unit / Black box (equivalence partitioning) |
| Objective | Verify `COMPANY_NONE` returns `TACTIONS_ERR_INVALID_COMPANY` |
| Preconditions | Active SP account `1` (`5000.00 TL`) |
| Inputs | `company=COMPANY_NONE`, `amountKurus=1000L` |
| Expected | `TACTIONS_ERR_INVALID_COMPANY`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T14b: PayBill above 2000.00 TL limit rejected
| Field | Value |
|---|---|
| Requirement / component | FR-04.2, GR-06.1, `tactions_payBill` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Verify `200001L` (`2000.01 TL`) is rejected |
| Preconditions | Active SP account `1` (`5000.00 TL`), `paid[EC]=0` |
| Inputs | `company=COMPANY_EC`, `amountKurus=200001L` |
| Expected | `TACTIONS_ERR_SESSION_LIMIT`; `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T15a: PayBill first half of exact limit
| Field | Value |
|---|---|
| Requirement / component | FR-04.2, `tactions_payBill` |
| Level / technique | Unit / Black box (boundary value) |
| Objective | Pay `1000.00 TL` toward `EC` limit |
| Preconditions | Active SP account `1` (`5000.00 TL`) |
| Inputs | `company=COMPANY_EC`, `amountKurus=100000L` |
| Expected | `TACTIONS_OK`; `paid[EC]=100000L` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T15b: PayBill reaching exact 2000.00 TL limit (kills M3-D)
| Field | Value |
|---|---|
| Requirement / component | FR-04.2, GR-04.1, FS-02.2, `tactions_payBill` |
| Level / technique | Unit / Black box (boundary value) & Mutation |
| Objective | Verify exact `PAYBILL_LIMIT` (`200000L`) succeeds (kills `M3-D` `>` vs `>=`) |
| Preconditions | After `TC-T15a` (`paid[EC]=100000L`) |
| Inputs | `company=COMPANY_EC`, `amountKurus=100000L` |
| Expected | `TACTIONS_OK`; balance `299990L`, `tx=2`, `paid[EC]=PAYBILL_LIMIT`, `history_count=2` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T16: Invalid plan fee returns 0
| Field | Value |
|---|---|
| Requirement / component | GR-05.1, `tactions_calculateFee` |
| Level / technique | Unit / White box (branch) |
| Objective | Cover `else return 0;` branch in `tactions_calculateFee` |
| Preconditions | None |
| Inputs | `tactions_calculateFee((Plan)99)` |
| Expected | `0L` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-T17a–TC-T17f: Withdrawal white-box branch and DU-path closure
| Field | Value |
|---|---|
| Requirement / component | FR-02.3, GR-03.1, GR-06.1, `tactions_withdrawal` |
| Level / technique | Unit / White box (branch & Data Flow) |
| Objective | Cover `NULL` `bank`/`session` (`17a`, `17b`), `ACCOUNT_DELETED`/`ACCOUNT_NONE` (`17c`, `17d`), `balance < fee` (`17e`), and Admin insufficient-funds DU-path (`17f`) |
| Preconditions | `setup_env()`, modified status/balance/role per case |
| Inputs | `TC-T17a`: `bank=NULL`; `TC-T17b`: `session=NULL`; `TC-T17c`: `ACCOUNT_DELETED`; `TC-T17d`: `ACCOUNT_NONE`; `TC-T17e`: `balance=2L, amt=1L`; `TC-T17f`: Admin `amt=200000L` |
| Expected | `TACTIONS_ERR_NOT_LOGGED_IN` (`17a–b`), `TACTIONS_ERR_ACCOUNT_NOT_FOUND` (`17c–d`), `TACTIONS_ERR_INSUFFICIENT_FUNDS` (`17e–f`); `state_unchanged` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

*(Note: Individual sub-IDs `TC-T17a`, `TC-T17b`, `TC-T17c`, `TC-T17d`, `TC-T17e`, `TC-T17f` are each logged separately in `docs/logs/m3_tests_log.txt`.)*

### TC-T18a–TC-T18k: Deposit white-box branch closure and small-amount deposit
| Field | Value |
|---|---|
| Requirement / component | FR-05.1, FR-06.1, GR-03.1, GR-06.1, `tactions_deposit` |
| Level / technique | Unit / White box (branch) |
| Objective | Cover all `deposit` error guards (`NULL`, `ROLE_NONE`, `<=0`, missing/`DELETED`/`NONE`, locked, disabled, `ROLE_UNKNOWN`, owner mismatch) and `amount < fee` with sufficient balance (`balance=10L, amt=3L -> 8L`) |
| Preconditions | `setup_env()`, modified preconditions per case (`18a`–`18k`) |
| Inputs | `TC-T18a..c`: not logged in; `TC-T18d`: `0L`/`-10L`; `TC-T18e`: `999`/`DELETED`/`NONE`; `TC-T18f`: locked; `TC-T18g`: disabled; `TC-T18h`: `(Role)99`; `TC-T18i..j`: owner mismatch; `TC-T18k`: `balance=10L, amt=3L` |
| Expected | Exact error code + `state_unchanged` for `18a–j`; `TACTIONS_OK` and `balance=8L` for `18k` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

*(Note: Individual sub-IDs `TC-T18a`, `TC-T18b`, `TC-T18c`, `TC-T18d`, `TC-T18e`, `TC-T18f`, `TC-T18g`, `TC-T18h`, `TC-T18i`, `TC-T18j`, `TC-T18k` are each logged separately in `docs/logs/m3_tests_log.txt`.)*

### TC-T19a–TC-T19j: PayBill white-box branch closure and Admin payBill
| Field | Value |
|---|---|
| Requirement / component | FR-04.1, FR-04.3, FR-06.1, GR-03.1, GR-04.2, GR-05.1, GR-06.1, `tactions_payBill` |
| Level / technique | Unit / White box (branch) |
| Objective | Cover all `payBill` error guards (`19a–g`, `19i–j`) and Admin limit-exempt `payBill` with SP/NP fees (`19h`) |
| Preconditions | `setup_env()`, modified preconditions per case (`19a`–`19j`) |
| Inputs | `TC-T19a..g`: auth/amount/account/lock/disabled/role/owner guards; `TC-T19h`: Admin `2500.00 TL` to `Arsenal` (SP) & `Chelsea` (NP); `TC-T19i..j`: `balance=2L/1000L` insufficient funds |
| Expected | Exact error code + `state_unchanged` for `19a–g, 19i–j`; `TACTIONS_OK`, `249995L`/`249990L`, `paid[EC]=0L` for `19h` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

*(Note: Individual sub-IDs `TC-T19a`, `TC-T19b`, `TC-T19c`, `TC-T19d`, `TC-T19e`, `TC-T19f`, `TC-T19g`, `TC-T19h`, `TC-T19i`, `TC-T19j` are each logged separately in `docs/logs/m3_tests_log.txt`.)*

### TC-T20a–TC-T20n: Transfer white-box branch closure, TRANSFER_LIMIT BVA, and Admin transfer
| Field | Value |
|---|---|
| Requirement / component | FR-03.1–03.3, FR-06.1, GR-03.1, GR-04.1, GR-04.2, GR-05.2, GR-06.1, FS-02.2, `tactions_transfer` |
| Level / technique | Unit / White box (branch) & BVA |
| Objective | Cover all source/target `transfer` error guards (`20a–j`, `20m–n`), exact `TRANSFER_LIMIT` (`100000L`) + `+1L` rejection (`20k`), and Admin limit-exempt transfer (`20l`) |
| Preconditions | `setup_env()`, modified preconditions per case (`20a`–`20n`) |
| Inputs | `TC-T20a..j`: source & target guards; `TC-T20k`: `100000L` then `1L`; `TC-T20l`: Admin `120000L`; `TC-T20m..n`: `balance=2L/1000L` insufficient funds |
| Expected | Exact error code + `state_unchanged` for rejected cases; `TACTIONS_OK` + both `transaction_count=1` for `20k` (first call) and `20l` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

*(Note: Individual sub-IDs `TC-T20a`, `TC-T20b`, `TC-T20c`, `TC-T20d`, `TC-T20e`, `TC-T20f`, `TC-T20g`, `TC-T20h`, `TC-T20i`, `TC-T20j`, `TC-T20k`, `TC-T20l`, `TC-T20m`, `TC-T20n` are each logged separately in `docs/logs/m3_tests_log.txt`.)*

---

## Part 2 — Integration & Gray-Box Tests (`tests/integration/test_integration.c`)

### TC-I01: End-to-end CSV load, validation, transactions, save, and reload
| Field | Value |
|---|---|
| Requirement / component | FR-02.1, FR-05.1, FS-03.1, FS-03.4, `storage.c` + `validate.c` + `money.c` + `accounts.c` + `transactions.c` |
| Level / technique | Integration / Gray box |
| Objective | Verify full cross-module data flow from `accounts.csv` through withdrawal + deposit to saved CSVs and reload |
| Preconditions | Temporary `accounts.csv` (`00020 Zeynep`, `00010 Ali 1000.00 SP`) |
| Inputs | `withdrawal 150.00`, `deposit 25.5` on `00010` |
| Expected | Final balance `875.40`, `tx=2`, `transactions.csv` has both rows, reload matches `87540L` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-I02: Gray-Box `parse_amount` boundaries and deposit `BALANCE_MAX` overflow
| Field | Value |
|---|---|
| Requirement / component | FR-05.3, GR-03.2, GR-06.1, `money.c` + `transactions.c` |
| Level / technique | Integration / Gray box |
| Objective | Verify `"99999.99"`, `"0.05"`, `"12.5"` parsing and exact `BALANCE_MAX` ceiling + `GR-06` overflow rejection |
| Preconditions | Active SP account `00001` (`99900.00 TL`), Admin session |
| Inputs | Deposit `100.04` (succeeds to `99999.99`), then deposit `0.06` (overflows by `+0.01`) |
| Expected | First `TACTIONS_OK` (`9999999L`), second `TACTIONS_ERR_BALANCE_OVERFLOW` with `tx=1, hist=1` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-I03: Transfer overflow rejection omitted from `transactions.csv`
| Field | Value |
|---|---|
| Requirement / component | FR-03.1, FR-03.4, GR-06.1, FS-03.4, FS-03.5, `transactions.c` + `storage.c` |
| Level / technique | Integration / Gray box |
| Objective | Verify rejected transfer never enters `history` or `transactions.csv`, while valid `9.99` transfer does |
| Preconditions | `00001 Ali (500.00)`, `00002 Veli (99990.00)` |
| Inputs | `transfer 10.00` (rejected), then `transfer 9.99` (accepted) |
| Expected | First `TACTIONS_ERR_BALANCE_OVERFLOW` (`hist=0`); second `TACTIONS_OK`, only `9.99` row in `transactions.csv` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-I04: `valid_company` and `payBill` `transactions.csv` company column
| Field | Value |
|---|---|
| Requirement / component | FR-04.1, FS-03.4, `validate.c` + `transactions.c` + `storage.c` |
| Level / technique | Integration / Gray box |
| Objective | Verify `valid_company("FI")` / `payBill` integration writes `paybill,00005,,,100.00,FI` |
| Preconditions | Active NP account `00005` (`300.00 TL`) |
| Inputs | `payBill` `COMPANY_FI` `100.00 TL` |
| Expected | `TACTIONS_OK`, balance `19990L`, `FI` row in `transactions.csv` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-I05: Disabled and deleted accounts rejected and filtered on save
| Field | Value |
|---|---|
| Requirement / component | GR-03.1, `transactions.c` + `storage.c` |
| Level / technique | Integration / Gray box |
| Objective | Verify disabled (`D`) and deleted accounts are rejected by `transactions.c` and deleted accounts are omitted from `accounts.csv` |
| Preconditions | `00001 (A)`, `00002 (D)`, `00003 (A -> ACCOUNT_DELETED)` |
| Inputs | `withdrawal` on `00002`, `deposit` on `00003`, `storage_save_session` |
| Expected | `TACTIONS_ERR_ACCOUNT_DISABLED` and `TACTIONS_ERR_ACCOUNT_NOT_FOUND`; `00003` absent from saved CSV |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-I06: Malformed CSV load leaves `Bank` clean
| Field | Value |
|---|---|
| Requirement / component | FS-01 (integration safety), `storage.c` |
| Level / technique | Integration / Gray box |
| Objective | Verify failed `storage_load_accounts` leaves `account_count == 0` |
| Preconditions | Malformed CSV with invalid amount `10.5` on line 3 |
| Inputs | `storage_load_accounts` |
| Expected | `STORAGE_FORMAT_ERROR`, `err_line=3`, `account_count=0` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

---

## Part 3 — Acceptance Tests (`tests/acceptance/test_acceptance.c`)

### TC-A01: Spec Section 4.3 Ahmet-Mehmet-Ayse end-to-end scenario
| Field | Value |
|---|---|
| Requirement / component | FR-02.1, FR-02.2, FR-03.1, FR-04.1, GR-05.2, GR-06.1, FS-02.2, FS-03.1, FS-03.4 |
| Level / technique | Acceptance / Black box (Spec Section 4.3) |
| Objective | Verify full Section 4.3 sequence including rejected `300.01 TL` second withdrawal (`GR-06`) and exact final CSVs |
| Preconditions | `00001 Ahmet A 1500.00 SP 0`, `00002 Mehmet A 300.00 NP 0`, `00003 Ayse D 50.00 SP 0`, Standard session (`Ahmet`) |
| Inputs | `withdrawal 200.00`, `withdrawal 300.01` (rejected), `transfer 100.00` (`00001->00002`), `paybill 50.00 EC` |
| Expected | `300.01` returns `TACTIONS_ERR_SESSION_LIMIT` (`129995L`, `tx=1`, `withdrawn=20000L`, `hist=1`); final `accounts.csv`: `1149.85 (tx=3)`, `400.00 (tx=1)`, `50.00 (tx=0)`; exact `transactions.csv` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-A02: Standard customer cumulative session limits
| Field | Value |
|---|---|
| Requirement / component | FR-02.2, FR-03.2, FR-04.2, GR-04.1, GR-06.1 |
| Level / technique | Acceptance / Black box (BVA) |
| Objective | Verify exact `500.00` / `1000.00` / `2000.00` (per `EC`, `CQ`, `FI`) limits and `+0.01` rejections |
| Preconditions | Active accounts `1` & `2`, Standard session (`Ahmet`) |
| Inputs | Exact limit then `+1L` for withdrawal, transfer, and each payBill company |
| Expected | Exact limits return `TACTIONS_OK`, `+1L` returns `TACTIONS_ERR_SESSION_LIMIT`, `history_count=5` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-A03: Admin session limit exemption, mandatory fees, and owner check
| Field | Value |
|---|---|
| Requirement / component | FR-02.1, FR-05.1, GR-04.2, GR-05.1 |
| Level / technique | Acceptance / Black box |
| Objective | Verify Admin executes `600.00 TL` withdrawal (SP fee `0.05`), rejects wrong owner, and executes NP deposit (NP fee `0.10`) |
| Preconditions | Active SP `1` (`5000.00`), NP `2` (`5000.00`), Admin session |
| Inputs | `withdrawal 600.00` (`Ahmet`), `withdrawal 10.00` (`Mehmet` -> wrong), `deposit 100.00` (`Mehmet`) |
| Expected | `439995L`, `TACTIONS_ERR_OWNER_MISMATCH`, `509990L` |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

### TC-A04: Aborted session (EOF before logout) and all-rejected session
| Field | Value |
|---|---|
| Requirement / component | GR-06.1, FS-03.5 |
| Level / technique | Acceptance / Black box |
| Objective | Verify disk `accounts.csv` stays unchanged on EOF before logout, and all-rejected session writes header-only `transactions.csv` |
| Preconditions | `00001 Ahmet A 100.00 SP 0` on disk |
| Inputs | Valid deposit without `storage_save_session`, then `withdrawal 200.00` (insufficient) + `storage_save_session` |
| Expected | Initial `accounts.csv` intact; `transactions.csv` contains header only |
| Actual | As expected (`docs/logs/m3_tests_log.txt`) |
| Verdict | Pass |

---

## Part 4 — Random / Shotgun Testing (`tests/random/test_random.c`)

### test_random_transactions: 300-iteration fixed-seed monetary shotgun suite
| Field | Value |
|---|---|
| Requirement / component | GR-03.2, GR-04.1, GR-06.1, FS-03.1 (`src/transactions.c`) |
| Level / technique | Unit & Integration / Random (Shotgun) testing |
| Objective | Exercise 300 randomized `withdrawal`, `deposit`, `transfer`, and `payBill` calls with boundary values and verify invariants |
| Preconditions | Shared `srand(42)` in `tests/random/test_random.c` after earlier module tests; 5-account fixture (`Active`, `Disabled`, `Locked`, `Deleted`) |
| Inputs | 300 deterministic pseudo-random operations (`rand()`, mixed roles, valid/invalid IDs, boundary & random amounts, companies) |
| Expected | `300/300` pass: full `Bank`/`Session` `memcmp` invariance on every error; `history_count == prev + 1`, `[BALANCE_MIN, BALANCE_MAX]`, and `ROLE_STANDARD` limits on every success |
| Actual | `300/300` passed, `0` failures (`docs/logs/m3_tests_log.txt`, `docs/logs/random_test_log.txt`) |
| Verdict | Pass |
