# Failure Testing and GR-06: src/accounts.c, src/validate.c, src/money.c

## Defects
| ID | Defect | Test | Fix | Result |
|---|---|---|---|---|
| F-M2-01 | `initial_balance > BALANCE_MAX` boundary edge (`M2-D`: `>` to `>=`) rejects exact `BALANCE_MAX` | `test_accounts.c :: test_create` (line 112) | Keep strict `>` comparison so exact `BALANCE_MAX` returns `ACC_OK` | Verified; mutant `M2-D` killed |
| F-M2-02 | Missing `a->transaction_count++` on account disable (`M2-S`) leaves counter unchanged | `test_accounts.c :: test_disable` (line 170) | Increment `transaction_count` when transitioning to `ACCOUNT_DISABLED` | Verified; mutant `M2-S` killed |
| F-M2-03 | Owner name length upper bound (`M2-V`: `len <= 20` to `len <= 21`) accepts 21-char names | `test_validate_money.c :: test_owner` (line 28) | Enforce `len <= 20` upper bound in `valid_owner` | Verified; mutant `M2-V` killed |

## GR-06: rejected operations change nothing
| Situation | Expected | Test cases |
|---|---|---|
| `NULL` arguments, non-admin session, invalid ID/owner/balance, duplicate ID | Returns matching `ACC_ERR_*`; account not created | `test_accounts.c :: test_create` (lines 80–90, 108–109), `test_find_and_usable` (lines 62–64, 70) |
| History write failure (`ACC_ERR_HISTORY`) on create, delete, disable, changeplan | `bank.account_count`, `status`, `plan`, and `transaction_count` remain unchanged | `test_accounts.c :: test_create` (lines 117–119), `test_delete` (lines 136–138), `test_disable` (lines 164–165), `test_changeplan` (lines 187–189) |
| Unauthorized, missing, deleted, non-active, owner mismatch, or `created_this_session` account | Returns matching `ACC_ERR_*`; no history call (`g_history_calls == 0`) and state unchanged | `test_accounts.c :: test_delete` (lines 129–133), `test_disable` (lines 157–161), `test_changeplan` (lines 180–184, 197–198), `test_extra` (lines 204–206) |
| Invalid account ID, owner name, company code, or malformed/out-of-range money string | Returns `0`; output parameter `kurus` remains unchanged (`-1`) | `test_validate_money.c :: test_account_id` (lines 11–16, 94), `test_owner` (lines 24–33, 100–101), `test_company` (lines 41–45, 104–105), `test_money` (lines 69–74, 110–119, 133) |