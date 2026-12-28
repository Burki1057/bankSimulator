# Bank Simulator

A command-line banking simulator written in C11. Accounts are loaded from a CSV file at login. At logout the updated accounts and the accepted changes of the session are saved.

## Requirements

| Tool | Used for |
|---|---|
| GCC with C11 support (developed with MinGW GCC 6.3.0) | Building the program and the tests |
| gcov (part of GCC) | Coverage reports |
| Windows PowerShell 5.1 | Test, coverage and mutation scripts |
| Git | Cloning; the test log records the commit |

The program uses only the C standard library.

## Build and run

Run all commands from the repository root. In PowerShell:

```powershell
New-Item -ItemType Directory -Force build | Out-Null
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude src/main.c src/accounts.c src/money.c src/session.c src/storage.c src/transactions.c src/validate.c -o build/bank.exe
.\build\bank.exe
```

The program reads `data/accounts.csv` and writes `transactions.csv`, both relative to the current directory.

A successful logout **overwrites** `data/accounts.csv`. To restore the sample data:

```powershell
git checkout -- data/accounts.csv
```

## Console conventions

### Input

- Each command and each value is entered on its own line. Enter a command first; the program then asks for its values one at a time.
- Commands and values are case-sensitive. Extra spaces are not removed from commands, numbers or codes.
- An invalid value ends the current command. The remaining prompts are skipped and the next line is read as a new command.
- End of input ends the program. On Windows, press `Ctrl+Z` and then `Enter`.

To replay a session from a file:

```powershell
Get-Content input.txt | .\build\bank.exe
```

### Commands and prompt order

| Command | Administrator is asked for | Standard user is asked for |
|---|---|---|
| `login` | Session type | Session type, Name |
| `logout` | nothing | nothing |
| `withdrawal` | Name, Account number, Amount | Account number, Amount |
| `deposit` | Name, Account number, Amount | Account number, Amount |
| `transfer` | Name, Account number, Target account number, Amount | Account number, Target account number, Amount |
| `paybill` | Name, Account number, Company, Amount | Account number, Company, Amount |
| `create` | Name, Account number, Initial balance | not authorized |
| `delete` | Name, Account number | not authorized |
| `disable` | Name, Account number | not authorized |
| `changeplan` | Name, Account number | not authorized |

For an administrator, `Name` is the owner of the account. For `transfer` it is the owner of the source account, and for `create` it is the owner of the new account.

The prompts are printed exactly as follows:

| Value | Prompt |
|---|---|
| Session type | `Session type (admin/standard):` |
| Name | `Name:` |
| Account number | `Account number:` |
| Target account number | `Target account number:` |
| Company | `Company (EC/CQ/FI):` |
| Amount | `Amount:` |
| Initial balance | `Initial balance:` |

### Accepted formats

| Value | Format | Examples |
|---|---|---|
| Session type | `admin` or `standard` | `admin` |
| Name | 1 to 20 characters, not blank, no commas or double quotes | `Ahmet` |
| Account number | Exactly 5 digits, `00001` to `99999` | `00001` |
| Company | `EC`, `CQ` or `FI` | `EC` |
| Amount, Initial balance | Digits, optionally a dot and 1 or 2 decimals, at most `99999.99` | `12`, `12.5`, `12.50` |

Signs, thousands separators, a decimal comma and forms such as `.5` or `12.` are invalid. An amount of zero is rejected for money commands and allowed as an initial balance.

### Messages

| Message | Meaning |
|---|---|
| `Login successful` | The session has started. |
| `Login rejected` | The name does not have a valid format. |
| `Already logged in` | `login` was entered during a session. |
| `Invalid session type` | The session type is not `admin` or `standard`. |
| `Cannot load accounts file` | `data/accounts.csv` is missing or invalid. No session is started. |
| `Not logged in` | The command needs a session. |
| `Not authorized` | The command is for administrators only. |
| `Invalid account number` | Wrong account number format. |
| `Invalid target account number` | Wrong target account number format. |
| `Invalid company` | Unknown company code. |
| `Invalid amount` | Wrong amount format. |
| `Transaction successful` | The command was accepted. |
| `Transaction rejected` | The command broke a banking rule. No data changed. |
| `Logged out` | Both files were saved and the session ended. |
| `Save failed` | A file could not be saved. The session stays open. |
| `Session cancelled` | Input ended during a session. Nothing was saved. |
| `Unknown command` | The line is not a command. |

### Error priority

When several rules fail, only the first one in this order is reported:

1. `Not logged in`
2. `Not authorized`
3. `Invalid account number`
4. `Invalid target account number` (`transfer`)
5. `Invalid company` (`paybill`)
6. `Invalid amount`
7. `Transaction rejected`

Each format is checked as soon as the value is entered. At `login`, `Cannot load accounts file` is reported before `Login rejected`.

All banking rules share the message `Transaction rejected`. They are checked in this order:

| Command | Order of checks |
|---|---|
| `withdrawal`, `paybill` | Amount above zero; account exists; not created in this session; active; owner matches; session limit; sufficient funds including the fee |
| `deposit` | Amount above zero; account exists; not created in this session; active; owner matches; fee covered; balance limit |
| `transfer` | Amount above zero; source exists, not new, active; owner matches; accounts differ; target exists, not new, active; session limit; sufficient funds including the fee; target balance limit |
| `create` | Valid name; account number not in use |
| `delete` | Valid name; account exists and is not deleted; owner matches; not created in this session |
| `disable` | As `delete`, then account active |
| `changeplan` | As `delete`, then account active and plan is `SP` |

## Banking rules

| Rule | Value |
|---|---|
| Fee per accepted money command | `SP` 0.05, `NP` 0.10, paid by the initiating account |
| Balance range | 0.00 to 99999.99 |
| Standard session limit for withdrawals | 500.00 in total |
| Standard session limit for transfers | 1000.00 in total |
| Standard session limit for bill payments | 2000.00 in total per company |

Limits exclude fees, do not apply to administrators and start again at each login. A new account has plan `SP` and can be used from the next session.

## Example session

With the sample data, the following input withdraws 200.00 from Ahmet's account:

```text
login
standard
Ahmet
withdrawal
00001
200
logout
```

Console output:

```text
Bank Simulator
Commands: login, logout, withdrawal, deposit,
transfer, paybill, create, delete, disable, changeplan
Session type (admin/standard):
Name:
Login successful
Account number:
Amount:
Transaction successful
Logged out
```

The account line becomes `00001,Ahmet,A,1299.95,SP,1`, and `transactions.csv` contains:

```text
command,account_id,target_id,owner,amount,company
withdrawal,00001,,,200.00,
```

## Data files

### `data/accounts.csv`

```text
account_id,owner,status,balance,plan,transaction_count
00001,Ahmet,A,1500.00,SP,0
```

| Field | Value |
|---|---|
| `account_id` | 5 digits, unique |
| `owner` | 1 to 20 characters, no commas or double quotes |
| `status` | `A` (active) or `D` (disabled) |
| `balance` | Exactly 2 decimals |
| `plan` | `SP` or `NP` |
| `transaction_count` | Whole number, 0 or more |

LF and CRLF line endings and a UTF-8 byte order mark are accepted. A file with only the header is valid. A blank line or any invalid record rejects the whole file. Saved accounts are sorted by account number; deleted accounts are not written.

### `transactions.csv`

One row per accepted change of the last saved session, in order. It is replaced at each logout. `target_id` is used by `transfer`, `owner` by `create`, `company` by `paybill`, and `amount` by money commands and `create`.

### Safe saving

New contents are first written to `.tmp` files. Neither file is replaced unless both were written.

## Tests

The scripts are written for Windows PowerShell.

| Command | What it does |
|---|---|
| `powershell -ExecutionPolicy Bypass -File .\run_tests.ps1` | Unit, random, CSV output and console tests. Log: `build/test_log.txt` |
| `powershell -ExecutionPolicy Bypass -File .\run_m3_tests.ps1` | Transaction unit, integration, acceptance and random tests |
| `powershell -ExecutionPolicy Bypass -File .\run_console_tests.ps1` | Console tests only |
| `powershell -ExecutionPolicy Bypass -File .\coverage.ps1` | Statement and branch coverage with gcov |
| `powershell -ExecutionPolicy Bypass -File .\mutation.ps1` | Runs the mutants in `mutants/` against `run_tests.ps1`. Results: `build/mutation/results.txt` |

The first two commands together run all automated tests. `run_tests.ps1` deletes the `build` folder before it starts.

A console test case is a folder in `tests/console/` with `input.txt`, `expected_output.txt` and, where needed, `accounts.csv`, `expected_accounts.csv` and `expected_transactions.csv`. Each case runs in its own folder under `build/`, so the sample data is not changed.

## Project layout

| Path | Contents |
|---|---|
| `src/`, `include/` | Source and header files |
| `data/` | Sample accounts file |
| `tests/` | Unit, integration, acceptance, random, output and console tests |
| `mutants/` | Mutant definitions |
| `docs/` | Test plan, traceability matrices, reports and results |
| `reports/` | Final project report |

## Known limitations

- A standard login checks the format of the name but does not check that an account with this name exists. Money commands on accounts of other owners are still rejected.
- `logout` ends the session but not the program. The program ends when the input ends.
- Input lines longer than 254 characters are split.
- Names are compared byte by byte. In a Windows console or pipe, names with non-ASCII letters may not match the names in a UTF-8 file.
- If `accounts.csv` is replaced and replacing `transactions.csv` then fails, the accounts file stays updated.
