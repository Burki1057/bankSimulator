# System Tests (Member 4)

Inputs are separated by `/`; each part is one line. Every case starts with the original data/accounts.csv.
Run on Linux with GCC 13. Repeat on Windows before submission.

| ID | Scenario | Input | Expected | Result |
|---|---|---|---|---|
| ST-01 | Ahmet withdraws 200.00 | `login/standard/Ahmet/withdrawal/00001/200/logout` | `00001,Ahmet,A,1299.95,SP,1` | Pass |
| ST-02 | Input ends without logout | `login/standard/Ahmet/withdrawal/00001/200` | `Session cancelled` | Pass |
| ST-03 | Command before login | `withdrawal` | `Not logged in` | Pass |
| ST-04 | Standard user runs admin command | `login/standard/Ahmet/delete/logout` | `Not authorized` | Pass |
| ST-05 | Second login | `login/admin/login/logout` | `Already logged in` | Pass |
| ST-06 | Over withdrawal limit | `login/standard/Ahmet/withdrawal/00001/500.01/logout` | `Transaction rejected` | Pass |
| ST-07 | Admin creates account | `login/admin/create/Ali/00009/50/logout` | `00009,Ali,A,50.00,SP,1` | Pass |
| ST-08 | Bad account number | `login/standard/Ahmet/withdrawal/1/logout` | `Invalid account number` | Pass |

The full example of specification section 4.3 is not covered: transfer and paybill are not implemented.